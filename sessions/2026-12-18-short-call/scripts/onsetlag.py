"""The onset lag (docs/research/firefly-sync.md on main, "Bench check plan", part 2): how far a listener's onset
crossing (the verdict's primaryStartMs) falls behind the call, per listener and distance, and how much it varies.

Needs the Node image with `start_ms=` / `heard_ms=` on the RB verdict line (main 270dfdc or later, by OTA) and RB
TRACE (7fb8bb77 or later). Per call variant (L, S4, S4flat as in shortreach.sh) and caller: every node muted, idle
calls off, band pinned to the pitch, onset per listener (pitchcal_thr.json) and preset B's two values live,
`RB log full` and `node.radio_log` on, so each listener's RB verdict line comes back as `NET log from=<node>`. The
caller plays --calls RB CALLs; after each one a broadcast `RB TRACE hold` freezes every node's trace the same moment
and each node answers `RB TRACE held ... t=<its millis>`; then every trace is read.

Two numbers per call and listener, both in ms:
- onset_after_arrival: the listener's start_ms against the first window of its own trace where the tone rises 10 dB
  over the quiet before it. One node, one clock: no radio in it, 8 ms resolution. This is the offset the detector adds.
- onset_after_call: the listener's start_ms against the caller's own call (the first rising window of the caller's
  trace), both placed by each node's hold time t=. Adds the sound's travel (~6 ms per 2 m) and however unevenly the
  broadcast hold lands.

Writes <out>/calls.jsonl (one line per call and node: hold t, the tone trace, the node's verdict lines of that call),
<out>/events.log, <out>/raw.log (everything the gateway printed), and with --report the table <out>/report.txt.
Ends (or on Ctrl+C) with RB TRACE off, RB log minimal, PARAM LOAD and mute on every node.

  python scripts/onsetlag.py COM14 --out lag_<date> [--pitch 2750] [--variants L,S4,S4flat] [--calls 6]
  python scripts/onsetlag.py --report lag_<date>       # the table only, from calls.jsonl, no boards
"""
import argparse
import datetime as dt
import json
import os
import re
import statistics
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
RR = os.path.join(HERE, "..", "..", "2026-12-11-room-reach")
VARIANTS = {
    "L": [],
    "S4": [("output.hop_trill_pulses", 4)],
    "S4flat": [("output.hop_trill_pulses", 4), ("output.trill_swell_pulses", 0)],
}
# Put back to the stored call's values after each variant (PARAM LOAD at the end restores everything anyway).
CALL_RESET = [("output.hop_trill_pulses", 10), ("output.trill_swell_pulses", 3)]
B = [("detection.scalar_max_duration_ms", 550), ("detection.amp_medium", 1200)]
POS = {"R2": (0, 0), "R1": (2, 0), "R5": (1, 1), "R3": (0, 2), "R4": (2, 2), "R8": (1, 3),
       "R7": (0, 4), "R6": (2, 4), "R11": (1, 5), "R9": (0, 6), "R10": (2, 6), "R12": (1, 7)}
WIN_MS = 8
RISE_DB = 10


def steps(a, b):
    # One step: the other node of the same pair, or a middle node and a corner of its square. Counted on the grid, not
    # in metres: the next node in the same column is as far away as the other of the pair (1.9 m), but two steps.
    nb = {n: [m for m in POS if (abs(POS[n][0] - POS[m][0]), abs(POS[n][1] - POS[m][1])) in ((2, 0), (1, 1))]
          for n in POS}
    seen, front, k = {a}, [a], 0
    while front:
        if b in front:
            return k
        nxt = []
        for n in front:
            for m in nb[n]:
                if m not in seen:
                    seen.add(m)
                    nxt.append(m)
        front, k = nxt, k + 1
    return 99


def rise_window(tone):
    """First window whose tone level is RISE_DB over the median of the 30 windows before it, holding for four
    windows (32 ms); values are 2 x dB. None when nothing rises. Two windows caught a 16 ms click about 1.2 s
    before the call at R12 (and now and then elsewhere), which read as a 1.1 s onset lag (2026-12-19)."""
    for i in range(30, len(tone) - 3):
        floor = statistics.median(tone[i - 30:i])
        if all(tone[i + k] >= floor + 2 * RISE_DB for k in range(4)):
            return i
    return None


# ---------------------------------------------------------------- the run (boards)

class Gateway:
    """The gateway's serial line. Every byte read is kept in raw.log and scanned for radio log lines, so that
    commands sent in between never swallow a listener's verdict line."""

    def __init__(self, port, out):
        import serial
        self.s = serial.Serial()
        self.s.port, self.s.baudrate, self.s.timeout = port, 115200, 0.05
        self.s.dtr = self.s.rts = False   # opening with DTR resets the gateway
        self.s.open()
        self.raw = open(os.path.join(out, "raw.log"), "a", encoding="utf-8")
        self.buf = ""
        self.loglines = []   # (pc time, node, line)

    def pump(self):
        data = self.s.read(65536).decode(errors="replace")
        if not data:
            return ""
        self.raw.write(data)
        self.raw.flush()
        self.buf += data
        lines = self.buf.split("\n")
        self.buf = lines.pop()
        for line in lines:
            m = re.search(r"NET log from=(\S+) (.*)", line)
            if m:
                self.loglines.append((time.time(), m.group(1), m.group(2).strip()))
        return data

    def write(self, line):
        self.pump()
        self.s.write((line + "\n").encode())

    def ask(self, node, line, timeout=3.0):
        """One command to one node; its reply lines, or None."""
        self.write("NET %s %s" % (node, line))
        end, text = time.time() + timeout, ""
        while time.time() < end:
            text += self.pump()
            if re.search(r"reply from=%s seq=\d+ done parts" % node, text):
                return [m.group(1).strip() for m in re.finditer(r"reply from=%s seq=\d+ part=\d+ (.*)" % node, text)]
        return None

    def ask_ok(self, node, line, pat, tries=4, timeout=3.0):
        for _ in range(tries):
            r = self.ask(node, line, timeout)
            if r and any(re.search(pat, x) for x in r):
                return r
        return None

    def wait(self, seconds):
        end, text = time.time() + seconds, ""
        while time.time() < end:
            text += self.pump()
        return text

    def close(self):
        self.s.close()


def run(a):
    os.makedirs(a.out, exist_ok=True)
    gw = Gateway(a.port, a.out)
    events = open(os.path.join(a.out, "events.log"), "a", encoding="utf-8")
    calls = open(os.path.join(a.out, "calls.jsonl"), "a", encoding="utf-8")
    skip = set(a.skip.split(","))
    nodes = [n for n in a.nodes.split(",") if n not in skip]
    onsets = json.load(open(a.onsets, encoding="utf-8")) if a.onsets else {}

    def log(t):
        line = "%s %s" % (dt.datetime.now().strftime("%Y-%m-%d %H:%M:%S"), t)
        print(line, flush=True)
        events.write(line + "\n")
        events.flush()

    def setp(n, path, value):
        if not gw.ask_ok(n, "PARAM SET %s %s" % (path, value), r"status=ok"):
            log("SETFAIL %s %s=%s" % (n, path, value))

    def prepare():
        for n in nodes:
            for path, value in [("output.silent", 1), ("behavior.call_enabled", 0),
                                ("behavior.band_range_low_hz", 250), ("behavior.band_range_high_hz", a.pitch),
                                ("behavior.band_range_low_hz", a.pitch), ("node.radio_log", a.radio_log)] + B:
                setp(n, path, value)
            for path, value in onsets.get(n, {}).items():
                setp(n, path, value)
            if not gw.ask_ok(n, "RB log full", r"."):
                log("LOGFAIL %s" % n)
            if not gw.ask_ok(n, "RB TRACE on hz=%d windows=375" % a.pitch, r"status=ok"):
                log("TRACEFAIL %s" % n)

    def restore():
        log("RESTORE: trace off, RB log minimal, PARAM LOAD, mute")
        for n in nodes:
            gw.ask(n, "RB TRACE off")
            gw.ask(n, "RB log minimal")
            gw.ask_ok(n, "PARAM LOAD", r"PARAM load", timeout=4.0)
            ok = gw.ask_ok(n, "PARAM SET output.silent 1", r"status=ok", tries=10)
            log("restored %s muted=%s" % (n, bool(ok)))

    try:
        log("START pitch=%d nodes=%s variants=%s calls=%d" % (a.pitch, ",".join(nodes), a.variants, a.calls))
        prepare()
        callers = [n for n in (a.callers.split(",") if a.callers else nodes) if n not in skip]
        for variant in a.variants.split(","):
            for caller in callers:
                for path, value in VARIANTS[variant]:
                    setp(caller, path, value)
                setp(caller, "output.silent", 0)
                gw.wait(0.8)
                for k in range(a.calls):
                    gw.loglines.clear()
                    r = gw.ask(caller, "RB CALL", 1.5)
                    queued = bool(r and any("queued" in x for x in r))
                    gw.wait(a.wait)
                    # one broadcast: every node freezes the same moment and answers with its millis
                    gw.write("NET * RB TRACE hold ms=%d" % a.hold_ms)
                    text = gw.wait(2.5)
                    holds = {m.group(1): int(m.group(2)) for m in re.finditer(
                        r"reply from=(\S+) seq=\d+ part=\d+ RB TRACE held n=\d+ win_ms=\d+ hz=\d+ t=(\d+)", text)}
                    got = 0
                    for n in nodes:
                        tr = gw.ask_ok(n, "RB TRACE get", r"RB TRACE done", tries=3, timeout=5.0)
                        tone = []
                        if tr:
                            parts = {}
                            for x in tr:
                                m = re.match(r"RBT tone (\d+) ([0-9a-f]*)", x)
                                if m:
                                    parts[int(m.group(1))] = [int(m.group(2)[i:i + 2], 16)
                                                              for i in range(0, len(m.group(2)), 2)]
                            tone = [v for i in sorted(parts) for v in parts[i]]
                            got += 1
                        else:
                            log("GETFAIL %s" % n)
                        verdicts = [line for _, src, line in gw.loglines if src == n and line.startswith("RB verdict")]
                        calls.write(json.dumps({"t": time.time(), "pitch": a.pitch, "variant": variant,
                                                "caller": caller, "k": k, "node": n, "queued": queued,
                                                "hold_t": holds.get(n), "win_ms": WIN_MS, "tone": tone,
                                                "verdicts": verdicts}) + "\n")
                    calls.flush()
                    log("%s %s call %d queued=%s holds %d/%d traces %d/%d" % (
                        variant, caller, k, queued, len(holds), len(nodes), got, len(nodes)))
                setp(caller, "output.silent", 1)
                for path, value in CALL_RESET:
                    setp(caller, path, value)
    finally:
        restore()
        gw.close()


# ---------------------------------------------------------------- the report (no boards)

def report(out):
    rows = [json.loads(l) for l in open(os.path.join(out, "calls.jsonl"), encoding="utf-8") if l.strip()]
    by_call = {}
    for r in rows:
        by_call.setdefault((r["variant"], r["caller"], r["k"]), {})[r["node"]] = r
    res = []   # (variant, caller, listener, steps, onset_after_arrival, onset_after_call, valid)
    for (variant, caller, k), nodes in by_call.items():
        c = nodes.get(caller)
        call_rel = None
        if c and c["hold_t"] is not None and c["tone"]:
            i = rise_window(c["tone"])
            if i is not None:
                call_rel = -(len(c["tone"]) - i) * WIN_MS   # ms before the hold, caller's clock
        for n, r in nodes.items():
            if n == caller or r["hold_t"] is None:
                continue
            for v in r["verdicts"]:
                m = re.search(r"start_ms=(\d+)", v)
                if not m:
                    continue
                start_rel = int(m.group(1)) - r["hold_t"]        # ms before the hold, listener's clock
                if not -a_hold_ms(r) <= start_rel <= 0:
                    continue                                     # not this call's verdict
                i = rise_window(r["tone"]) if r["tone"] else None
                arr_rel = -(len(r["tone"]) - i) * WIN_MS if i is not None else None
                res.append((variant, caller, n, steps(caller, n),
                            start_rel - arr_rel if arr_rel is not None else None,
                            start_rel - call_rel if call_rel is not None else None,
                            "valid=1" in v))
    lines = ["variant steps | verdicts (valid) | onset after arrival: median, p10-p90 ms | onset after call: median, "
             "p10-p90 ms"]

    def stats(v):
        v = sorted(x for x in v if x is not None)
        if not v:
            return "-"
        q = lambda f: v[min(len(v) - 1, int(f * len(v)))]
        return "%d, %d..%d (n %d)" % (statistics.median(v), q(0.1), q(0.9), len(v))

    for variant in VARIANTS:
        for st in (1, 2, 3):
            sel = [x for x in res if x[0] == variant and min(x[3], 3) == st]
            if not sel:
                continue
            lines.append("%s %s | %d (%d) | %s | %s" % (variant, "3+" if st == 3 else st, len(sel),
                                                       sum(1 for x in sel if x[6]), stats([x[4] for x in sel]),
                                                       stats([x[5] for x in sel])))
    lines.append("")
    lines.append("per listener, valid verdicts, all variants: onset after arrival median (n)")
    for n in sorted({x[2] for x in res}, key=lambda s: int(s.lstrip("R"))):
        v = [x[4] for x in res if x[2] == n and x[6] and x[4] is not None]
        if v:
            lines.append("%s %d (%d)" % (n, statistics.median(v), len(v)))
    text = "\n".join(lines)
    print(text)
    open(os.path.join(out, "report.txt"), "w", encoding="utf-8").write(text + "\n")


def a_hold_ms(r):
    return len(r["tone"]) * WIN_MS if r["tone"] else 3000


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("port", nargs="?")
    ap.add_argument("--out")
    ap.add_argument("--report", help="a run's folder: print and write its table, no boards")
    ap.add_argument("--pitch", type=int, default=2750)
    ap.add_argument("--variants", default="L,S4,S4flat")
    ap.add_argument("--calls", type=int, default=6)
    ap.add_argument("--nodes", default="R2,R3,R4,R5,R6,R7,R8,R9,R10,R11,R12")
    ap.add_argument("--skip", default="R1,R7")
    ap.add_argument("--callers", default="", help="default: every node")
    ap.add_argument("--onsets", default=os.path.join(RR, "pitchcal_thr.json"))
    ap.add_argument("--radio-log", type=int, default=10, help="node.radio_log while running (lines per second)")
    ap.add_argument("--wait", type=float, default=0.9, help="s from the RB CALL reply to the trace hold (roomcap.py)")
    ap.add_argument("--hold-ms", type=int, default=2600)
    a = ap.parse_args()
    if a.report:
        report(a.report)
        return
    if not a.port or not a.out:
        ap.error("a port and --out, or --report <folder>")
    run(a)


if __name__ == "__main__":
    main()
