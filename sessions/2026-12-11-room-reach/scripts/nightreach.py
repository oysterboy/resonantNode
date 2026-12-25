"""Night run: who hears whom, one pitch at a time, repeated through the night (owner, 2026-12-15: find the missing
links and one-way directions, how they change with pitch and over time, for repositioning the next day).

Per matrix: every node muted with idle calls off and its band range pinned to one pitch (live, nothing saved); each
caller in turn is unmuted, plays `--n` RB CALLs, is muted again; every listener's own heard.valid /
heard.strength_sum counters (RB STATUS) before and after give its row. Counters come from one broadcast
`NET * RB STATUS`, the nodes that did not answer are asked one by one; a sweep after a caller is the next caller's
"before". Between matrices: NET PING to all (build, uptime): a node that rebooted gets its live settings again and is
logged; a node not on the Node build (or silent) is left out of that matrix.

At the end (or Ctrl+C): PARAM LOAD on every node (its stored params), then output.silent 1 (muted, nothing saved).

  python nightreach.py COM14 --out night/ [--pitches 500,750,...] [--n 8] [--gap 3.0] [--until 05:00] [--passes 1]

Writes <out>/matrices.jsonl (one line per caller per matrix), <out>/events.log.
"""
import argparse
import datetime as dt
import json
import os
import random
import re
import sys
import time

import serial

NODES = ["R1", "R2", "R3", "R4", "R5", "R6", "R7", "R8", "R9", "R10", "R11", "R12"]
NODE_BUILDS = ("38b6853f", "7fb8bb77", "3cbcfe83", "5ec485b4", "14a4c3d4", "6f4775c7", "8cba7e7a", "cea7dd63", "01d3e3f0", "161f15e7", "ffea9baa")  # rc3, + room capture, + OTA speed-up, + history 784 ms

ap = argparse.ArgumentParser()
ap.add_argument("port")
ap.add_argument("--out", required=True)
ap.add_argument("--pitches", default="500,750,1000,1500,2000,2500,3000,3500,4000,5000,6000")
ap.add_argument("--reference", type=int, default=3000, help="first pitch of every pass")
ap.add_argument("--n", type=int, default=8)
ap.add_argument("--gap", type=float, default=3.0)
ap.add_argument("--until", default="", help="HH:MM: no matrix starts that would end after this")
ap.add_argument("--passes", type=int, default=99)
ap.add_argument("--span", type=int, default=0, help="Hz above the pitch for the range top (a rise needs its steps: 750 for four)")
ap.add_argument("--reasons", default="", help="pitches (Hz, comma-separated) where listeners near the caller log why they refuse")
ap.add_argument("--reasons-m", type=float, default=2.3, help="listeners closer than this (m, layout.txt) log reasons: 2.3 = the neighbours and the next node in the same column (3.4 until 2026-12-25, on rows taken as 1.645 m: the same listeners)")
ap.add_argument("--extra", default="", help="path=value,...: set on every node before each matrix (a call variant)")
ap.add_argument("--extra-node", default="", help="JSON file {node: {path: value}}: set per node after --extra (a per-listener threshold)")
ap.add_argument("--skip", default="", help="nodes left out as caller and listener (comma-separated); they stay as they are, muted after a restore")
ap.add_argument("--listen", type=int, default=0, help="seconds: no caller; every node muted, count what it detects on its own (room noise floor, false alarms) per pitch window")
ap.add_argument("--start-at", default="", help="HH:MM: wait until then")
a = ap.parse_args()
os.makedirs(a.out, exist_ok=True)
pitches = [int(p) for p in a.pitches.split(",")]
extra = tuple(tuple(kv.split("=", 1)) for kv in a.extra.split(",") if kv)
extra_node = json.load(open(a.extra_node, encoding="utf-8")) if a.extra_node else {}

s = serial.Serial()
s.port, s.baudrate, s.timeout = a.port, 115200, 0.1
s.dtr = s.rts = False
s.open()
reasons_pitches = {int(p) for p in a.reasons.split(",") if p}
A_M, B_M = 0.95, 0.95  # layout.txt: column and row step (R2-R1 and R2-R3 1.9 m; owner, 2026-12-25)
POS = {"R2": (0, 0), "R1": (2, 0), "R5": (1, 1), "R3": (0, 2), "R4": (2, 2), "R8": (1, 3),
       "R7": (0, 4), "R6": (2, 4), "R11": (1, 5), "R9": (0, 6), "R10": (2, 6), "R12": (1, 7)}


def dist_m(x, y):
    return ((POS[x][0] - POS[y][0]) ** 2 * A_M ** 2 + (POS[x][1] - POS[y][1]) ** 2 * B_M ** 2) ** 0.5


reasons = open(os.path.join(a.out, "reasons.log"), "a", encoding="utf-8")
tag = [""]  # "pitch caller" while reasons are logged, else ""
stray = {}  # node -> mirrored log lines seen while no reasons were asked for (a node whose radio_log stayed on)


def rd():
    """Read what the gateway has; mirrored node log lines go to reasons.log while a caller plays."""
    b = s.read(65536)
    if b and b"NET log from=" in b:
        for ln in b.decode(errors="replace").splitlines():
            if "NET log from=" in ln:
                rest = ln.split("NET log from=", 1)[1].strip()
                if tag[0]:
                    reasons.write("%s %s %s\n" % (now(), tag[0], rest))
                else:
                    stray[rest.split(" ", 1)[0]] = stray.get(rest.split(" ", 1)[0], 0) + 1
        reasons.flush()
    return b


def radio_check(where):
    """Logs the gateway's own counters and the nodes that mirrored log lines unasked since the last check: the two
    suspects for the dropouts late in a run (2026-12-17: links clean when quiet, 180/180 pings)."""
    g = re.search(r"rx=\d+ rejected=\d+ queue_full=\d+ tx=\d+ tx_failed=\d+ outbox_full=\d+", send("NET STATUS", 0.6))
    log("RADIO %s gateway %s stray_log %s" % (where, g.group(0) if g else "?",
                                            " ".join("%s=%d" % kv for kv in sorted(stray.items())) or "-"))
    stray.clear()


def drain():
    end = time.time() + 0.05
    while time.time() < end:
        rd()


def pump(sec):
    end = time.time() + sec
    while time.time() < end:
        rd()


events = open(os.path.join(a.out, "events.log"), "a", encoding="utf-8")
mats = open(os.path.join(a.out, "matrices.jsonl"), "a", encoding="utf-8")


def now():
    return dt.datetime.now().strftime("%Y-%m-%d %H:%M:%S")


def log(t):
    line = "%s %s" % (now(), t)
    print(line, flush=True)
    events.write(line + "\n")
    events.flush()


def send(line, wait):
    drain()
    s.write((line + "\n").encode())
    end, buf = time.time() + wait, b""
    while time.time() < end:
        buf += rd()
    return buf.decode(errors="replace")


def ask(node, line, timeout):
    """Send `line` to one node; return its reply text as soon as the gateway reports the reply done."""
    drain()
    s.write(("NET %s %s\n" % (node, line)).encode())
    end, buf = time.time() + timeout, b""
    pat = re.compile(r"reply from=%s seq=\d+ done parts" % node)
    while time.time() < end:
        buf += rd()
        if pat.search(buf.decode(errors="replace")):
            break
    return replies(buf.decode(errors="replace")).get(node, "")


def replies(text):
    """{node: joined reply text}"""
    out = {}
    for ln in text.splitlines():
        m = re.search(r"reply from=(R\d+) .*?part=\d+ (.*)", ln)
        if m:
            out[m.group(1)] = out.get(m.group(1), "") + " " + m.group(2)
    return out


def set_all(nodes, path, value):
    """PARAM SET on every node, broadcast first, then one by one where no ok came back. -> nodes that failed."""
    got = replies(send("NET * PARAM SET %s %s" % (path, value), 3.0))
    bad = [n for n in nodes if "status=ok" not in got.get(n, "")]
    for n in list(bad):
        for _ in range(3):
            if "status=ok" in ask(n, "PARAM SET %s %s" % (path, value), 2.5):
                bad.remove(n)
                break
    return bad


def set_one(n, path, value, tries=4):
    for _ in range(tries):
        if "status=ok" in ask(n, "PARAM SET %s %s" % (path, value), 2.5):
            return True
    return False


windows = {}  # node -> "low-high": the detector's applied listening window, from the last RB STATUS


def counters(nodes):
    """{node: (valid, strength_sum)} for the nodes that answered. One node at a time: a broadcast's twelve long
    replies arrive broken (measured 2026-12-15: none of twelve carried the counters)."""
    out = {}
    for n in nodes:
        for attempt in range(3):
            txt = ask(n, "RB STATUS", 3.5)
            v = re.search(r"heard\.valid=(\d+)", txt)
            m = re.search(r"heard\.strength_sum=(\d+)", txt)
            if v and m:
                out[n] = (int(v.group(1)), int(m.group(1)))
                w = re.findall(r"(?<![a-z_.])band=(\d+)-(\d+)", txt)
                if w:
                    windows[n] = "%s-%s" % w[-1]
                break
    return out


def ping():
    """{node: (build, uptime_s)}"""
    got = replies(send("NET * NET PING", 3.0))
    for n in NODES:
        if n not in got:
            got.update(replies(send("NET %s NET PING" % n, 1.6)))
    out = {}
    for n, txt in got.items():
        b = re.search(r"build=(\w+)", txt)
        u = re.search(r"uptime_s=(\d+)", txt)
        role = re.search(r"role=(\w+)", txt)
        out[n] = (b.group(1) if b else "?", int(u.group(1)) if u else -1, role.group(1) if role else "node")
    return out


last_uptime = {}


def prepare(pitch):
    """Ping, find the usable nodes, put every one on mute / idle off / the pitch. -> usable nodes."""
    radio_check("before %d" % pitch)
    p = ping()
    usable = []
    for n in NODES:
        if n not in p:
            log("ABSENT %s (no ping)" % n)
            continue
        build, up, role = p[n]
        if n in last_uptime and 0 <= up < last_uptime[n]:
            log("REBOOT %s uptime %d after %d" % (n, up, last_uptime[n]))
        last_uptime[n] = up
        if n in a.skip.split(","):
            log("SKIP %s (--skip)" % n)
            continue
        if build not in NODE_BUILDS or role == "jingle":
            log("SKIP %s build=%s role=%s" % (n, build, role))
            continue
        usable.append(n)
    # radio_log 0 first: a listener whose log-off failed keeps mirroring its console by radio, the traffic makes the
    # next commands fail too, and the run degrades towards its end (2026-12-16: R12, then R11, then most nodes)
    for path, value in (("node.radio_log", 0), ("output.silent", 1), ("behavior.call_enabled", 0), ("behavior.band_range_low_hz", 250),
                        ("behavior.band_range_high_hz", pitch + a.span), ("behavior.band_range_low_hz", pitch)) + extra:
        bad = set_all(usable, path, value)
        for n in bad:
            log("SETFAIL %s %s=%s, left out" % (n, path, value))
            usable.remove(n)
    for n in list(usable):
        for path, value in extra_node.get(n, {}).items():
            if not set_one(n, path, value):
                log("SETFAIL %s %s=%s, left out" % (n, path, value))
                usable.remove(n)
                break
    return usable


def matrix(pas, pitch):
    usable = prepare(pitch)
    log("MATRIX pass=%d pitch=%d nodes=%s" % (pas, pitch, ",".join(usable)))
    t0 = time.time()
    before = counters(usable)
    # Every node should listen around the pinned pitch (band per node: the window follows the base).
    log("WINDOWS @%d %s" % (pitch, " ".join("%s=%s" % (n, windows.get(n, "?")) for n in usable)))
    for n in usable:
        w = windows.get(n)
        if w and not (int(w.split("-")[0]) <= pitch <= int(w.split("-")[1])):
            log("OFFPITCH %s window %s does not hold %d" % (n, w, pitch))
    for caller in usable:
        if not set_one(caller, "output.silent", 0):
            log("UNMUTEFAIL %s" % caller)
            continue
        near = []
        if pitch in reasons_pitches:
            near = [b for b in usable if b != caller and dist_m(caller, b) < a.reasons_m]
            for b in near:
                ask(b, "RB log full", 1.5)
                ask(b, "PARAM SET node.radio_log 10", 1.5)
            tag[0] = "%d %s" % (pitch, caller)
        time.sleep(0.8)
        queued = 0
        for _ in range(a.n):
            t1 = time.time()
            queued += "queued" in ask(caller, "RB CALL", 1.5)
            pump(max(0.0, a.gap - (time.time() - t1)))
        pump(1.5)
        tag[0] = ""
        for b in near:
            if not set_one(b, "node.radio_log", 0, tries=10):
                log("LOGOFFFAIL %s" % b)
            ask(b, "RB log minimal", 1.5)
        if not set_one(caller, "output.silent", 1):
            log("MUTEFAIL %s: it stays unmuted but idle calls are off" % caller)
        after = counters(usable)
        row = {}
        for b in usable:
            if b == caller:
                continue
            if b in before and b in after:
                d = after[b][0] - before[b][0]
                row[b] = [d, round((after[b][1] - before[b][1]) / d) if d > 0 else 0]
            else:
                row[b] = None
        rec = {"t": now(), "pass": pas, "pitch": pitch, "caller": caller, "n": a.n, "queued": queued, "row": row,
               "windows": {n: windows.get(n) for n in usable}}
        mats.write(json.dumps(rec) + "\n")
        mats.flush()
        log("%s @%d queued %d/%d: %s" % (caller, pitch, queued, a.n, " ".join(
            "%s=%s" % (b, v[0] if v else "-") for b, v in row.items())))
        before = after
    log("MATRIX done pass=%d pitch=%d in %.0f s" % (pas, pitch, time.time() - t0))
    return time.time() - t0


def listen(pas, pitch):
    """No caller: all muted at the pitch; each node's valid count over --listen s is what the room alone triggers."""
    usable = prepare(pitch)
    log("LISTEN pass=%d pitch=%d nodes=%s for %d s" % (pas, pitch, ",".join(usable), a.listen))
    t0 = time.time()
    before = counters(usable)
    pump(a.listen)
    after = counters(usable)
    row = {b: ([after[b][0] - before[b][0]] if b in before and b in after else None) for b in usable}
    rec = {"t": now(), "pass": pas, "pitch": pitch, "listen_s": a.listen, "row": row}
    open(os.path.join(a.out, "listen.jsonl"), "a", encoding="utf-8").write(json.dumps(rec) + "\n")
    log("LISTEN done @%d: %s" % (pitch, " ".join("%s=%s" % (b, v[0] if v else "-") for b, v in row.items())))
    return time.time() - t0


def until_ts(hhmm):
    if not hhmm:
        return None
    h, m = map(int, hhmm.split(":"))
    t = dt.datetime.now().replace(hour=h, minute=m, second=0, microsecond=0)
    if t < dt.datetime.now():
        t += dt.timedelta(days=1)
    return t.timestamp()


def restore():
    radio_check("end")
    log("RESTORE: PARAM LOAD, then mute")
    for n in NODES:
        for _ in range(3):
            if "PARAM load stored=" in ask(n, "PARAM LOAD", 4.0):
                break
        ok = set_one(n, "output.silent", 1, tries=10)
        silent = "silent=1" in ask(n, "NET PING", 2.5)
        log("restored %s muted=%s ping_silent=%s" % (n, ok, silent))


start_ts = until_ts(a.start_at)
if start_ts:
    log("waiting until %s" % a.start_at)
    while time.time() < start_ts:
        time.sleep(20)
stop_ts = until_ts(a.until)
rng = random.Random(1215)
est = 420.0
try:
    for pas in range(a.passes):
        rest = [p for p in pitches if p != a.reference]
        order = sorted(rest) if pas % 3 == 0 else (sorted(rest, reverse=True) if pas % 3 == 1 else rng.sample(rest, len(rest)))
        if a.reference in pitches:
            order = [a.reference] + order
        log("PASS %d order %s" % (pas, order))
        for pitch in order:
            if stop_ts and time.time() + est > stop_ts:
                raise StopIteration
            took = listen(pas, pitch) if a.listen else matrix(pas, pitch)
            est = max(est, took * 1.1)
except (StopIteration, KeyboardInterrupt):
    log("stop")
finally:
    restore()
    s.close()
