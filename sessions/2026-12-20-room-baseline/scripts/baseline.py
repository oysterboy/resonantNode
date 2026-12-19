"""Room baseline at this geometry, issue #104 A3 (owner 2026-12-19): the reference for the next room, by radio, nobody
on site. Built on 2026-12-11-room-reach/scripts/roomcap.py (traces and clips) and tools/bench/netparams.py (every SET
matched to its reply and read back).

Three fixed emitters (default R1, R6, R12: front, middle, back), the other nodes listen. The Node image has no TONE
command, so every signal is the Node's own call shaped by output.* params on the emitter, played with RB CALL:
  silence   no emitter; every node traces each calibration pitch, frozen together --silence-holds times (the floor)
  beep      one 200 ms pulse (hop_steps 1, no trill, no click) at each calibration pitch, --beeps repeats
  wide      the same beep at 300 ... 7900 Hz (the image's top tone): the slow sweep as steps
  calls     at 2750 Hz: the B long call, the short call S4flat, trill-taper-rise
  impulse   one 10 ms pulse at each calibration pitch, and a 10 ms broadband click (output.broadband_level 100)
After each call every node freezes its RB TRACE ring at the same moment (`NET * RB TRACE hold`, 8 ms windows,
broadband and at the pitch, 2 x dB) and is read one by one into traces.jsonl. The emitter and --clip listeners record a
raw clip of the first call of the `calls` and `impulse` signals (clips/*.wav). Ends with PARAM LOAD and mute.

usage: baseline.py <gateway port> --out <dir> [--emitters R1,R6,R12] [--signals silence,beep,wide,calls,impulse]
                   [--clip R8,R10] [--dry]
Then: analyse.py <dir> for the table (level per pitch per pair with distance, floor, decay).
"""
import argparse, base64, datetime as dt, json, os, re, struct, sys, time, wave

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "..", "tools", "bench"))
import netparams  # noqa: E402

CAL = [2250, 2500, 2750, 3000, 3250, 3500, 3750]
WIDE = [300, 500, 1000, 1500, 2000, 4000, 5000, 6000, 7000, 7900]
BASE = {"output.hop_enabled": 1, "output.hop_gap_ms": 0, "output.trill_pulse_jitter_ms": 0, "output.trill_droop_hz": 0,
        "output.trill_shape_scope": 0, "output.broadband_scope": 0, "output.broadband_low_hz": 6500,
        "output.idle_announce_enabled": 0}
BEEP = dict(BASE, **{"output.hop_steps": 1, "output.hop_pulse_ms": 200, "output.hop_trill_pulses": 0,
                     "output.trill_swell_pulses": 0, "output.trill_fade_ms": 0, "output.broadband_level": 0})
IMPULSE = dict(BEEP, **{"output.hop_pulse_ms": 10})
CLICK = dict(IMPULSE, **{"output.broadband_level": 100})
LONG = dict(BASE, **{"output.hop_steps": 1, "output.hop_pulse_ms": 25, "output.hop_trill_pulses": 10,
                     "output.hop_trill_gap_ms": 15, "output.trill_pulse_end_ms": 15, "output.trill_swell_pulses": 3,
                     "output.trill_fade_ms": 4, "output.broadband_level": 15})
SHORT = dict(LONG, **{"output.hop_trill_pulses": 4, "output.trill_swell_pulses": 0})
TTR = dict(BASE, **{"output.hop_steps": 4, "output.hop_pulse_ms": 25, "output.hop_trill_pulses": 7,
                    "output.hop_trill_gap_ms": 15, "output.trill_pulse_end_ms": 15, "output.trill_swell_pulses": 0,
                    "output.trill_fade_ms": 0, "output.broadband_level": 0})

ap = argparse.ArgumentParser()
ap.add_argument("port")
ap.add_argument("--out", required=True)
ap.add_argument("--nodes", default=",".join("R%d" % i for i in range(1, 13)))
ap.add_argument("--emitters", default="R1,R6,R12")
ap.add_argument("--signals", default="silence,beep,wide,calls,impulse")
ap.add_argument("--beeps", type=int, default=5)
ap.add_argument("--silence-holds", type=int, default=6)
ap.add_argument("--clip", default="R8,R10")
ap.add_argument("--clip-ms", type=int, default=1500)
ap.add_argument("--hold-ms", type=int, default=2600)
ap.add_argument("--wait", type=float, default=0.9)
ap.add_argument("--dry", action="store_true")
a = ap.parse_args()
nodes = a.nodes.split(",")
emitters = a.emitters.split(",")
clipnodes = [n for n in a.clip.split(",") if n]
signals = a.signals.split(",")


def plan():
    """(signal, pitch, shape, repeats, clip?) in order."""
    p = []
    if "silence" in signals:
        p += [("silence", hz, None, a.silence_holds, False) for hz in CAL]
    if "beep" in signals:
        p += [("beep", hz, BEEP, a.beeps, False) for hz in CAL]
    if "wide" in signals:
        p += [("wide", hz, BEEP, 2, False) for hz in WIDE]
    if "calls" in signals:
        p += [("call_long", 2750, LONG, 3, True), ("call_short", 2750, SHORT, 3, True), ("call_ttr", 2750, TTR, 3, True)]
    if "impulse" in signals:
        p += [("impulse", hz, IMPULSE, 3, hz == 2750) for hz in CAL] + [("click", 2750, CLICK, 3, True)]
    return p


if a.dry:
    n = 0
    for sig, hz, shape, rep, clip in plan():
        k = rep if shape is None else rep * len(emitters)
        n += k
        print("%-10s %5d Hz  %s x%d%s" % (sig, hz, "no emitter" if shape is None else ",".join(emitters), rep, "  clips" if clip else ""))
    print("%d holds, about %.0f min (12 s per hold, clips extra)" % (n, n * 12 / 60))
    sys.exit(0)

os.makedirs(os.path.join(a.out, "clips"), exist_ok=True)
events = open(os.path.join(a.out, "events.log"), "a", encoding="utf-8")
traces = open(os.path.join(a.out, "traces.jsonl"), "a", encoding="utf-8")
link = netparams.Link(netparams.open_port(a.port), radio=True, log=open(os.path.join(a.out, "radio.log"), "a", encoding="utf-8"))
s = link.ser


def log(t):
    line = "%s %s" % (dt.datetime.now().strftime("%Y-%m-%d %H:%M:%S"), t)
    print(line, flush=True)
    events.write(line + "\n")
    events.flush()


def ask(node, line, timeout=3.0):
    s.read(65536)
    s.write(("NET %s %s\n" % (node, line)).encode())
    end, buf = time.time() + timeout, ""
    while time.time() < end:
        buf += s.read(65536).decode(errors="replace")
        if re.search(r"reply from=%s seq=\d+ done parts" % node, buf):
            # a part after a lost fragment (gap=1) may be cut short: dropped
            return [m.group(1) for m in re.finditer(r"reply from=%s seq=\d+ part=\d+ (?!gap=1 )(.*)" % node, buf)]
    return None


def ask_ok(node, line, pat, tries=4, timeout=3.0):
    for _ in range(tries):
        r = ask(node, line, timeout)
        if r and any(re.search(pat, x) for x in r):
            return r
    return None


def mulaw_decode(b):
    b = ~b & 0xFF
    sign, exp, mant = b & 0x80, (b >> 4) & 7, b & 0x0F
    v = (((mant << 3) + 0x84) << exp) - 0x84
    return -v if sign else v


def fetch_clip(node, path):
    st = ask_ok(node, "RB CLIP status", r"len=")
    total = int(re.search(r"len=(\d+)", " ".join(st)).group(1)) if st else 0
    rate = int(re.search(r"rate=(\d+)", " ".join(st)).group(1)) if st else 16000
    peak = re.search(r"peak=(\d+)", " ".join(st)).group(1) if st else "?"
    data, have, off = bytearray(total), 0, 0
    while off < total:
        r = ask_ok(node, "RB CLIP get off=%d len=1440" % off, r"RB CLIP got", tries=4, timeout=6.0)
        for x in (r or []):
            m = re.match(r"RBC (\d+) (\S+)", x)
            if m:
                chunk = base64.b64decode(m.group(2))
                data[int(m.group(1)):int(m.group(1)) + len(chunk)] = chunk
                have += len(chunk)
        if not r:
            log("CLIPFAIL %s off=%d" % (node, off))
        off += 1440
    with wave.open(path, "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(rate)
        w.writeframes(b"".join(struct.pack("<h", mulaw_decode(x)) for x in data))
    ask(node, "RB CLIP free")
    log("CLIP %s %s bytes=%d/%d peak=%s" % (node, os.path.basename(path), have, total, peak))


def parse_trace(lines):
    bb, tone = {}, {}
    for x in lines:
        m = re.match(r"RBT (bb|tone) (\d+) ([0-9a-f]*)", x)
        if m:
            vals = [int(m.group(3)[i:i + 2], 16) for i in range(0, len(m.group(3)), 2)]
            (bb if m.group(1) == "bb" else tone)[int(m.group(2))] = vals
    flat = lambda d: [v for k in sorted(d) for v in d[k]]
    return flat(bb), flat(tone)


def hold_and_read(sig, hz, emitter, k):
    s.read(65536)
    s.write(("NET * RB TRACE hold ms=%d\n" % a.hold_ms).encode())
    time.sleep(2.5)
    got = 0
    for n in nodes:
        r = ask_ok(n, "RB TRACE get", r"RB TRACE done", tries=3, timeout=5.0)
        if not r:
            log("GETFAIL %s" % n)
            continue
        bb, tone = parse_trace(r)
        traces.write(json.dumps({"t": time.time(), "signal": sig, "pitch": hz, "emitter": emitter, "k": k, "node": n,
                                 "win_ms": 8, "bb": bb, "tone": tone}) + "\n")
        got += 1
    traces.flush()
    return got


def setall(values, who):
    for n in who:
        w = link.apply(n, values, 4)
        if w:
            log("SETFAIL %s %s" % (n, netparams.describe(w, values)))


def trace_on(hz):
    for n in nodes:
        if not ask_ok(n, "RB TRACE on hz=%d windows=375" % hz, r"status=ok"):
            log("TRACEFAIL %s" % n)


def restore():
    log("RESTORE: trace off, clip free, PARAM LOAD, mute")
    for n in nodes:
        ask(n, "RB TRACE off")
        ask(n, "RB CLIP free")
        ask_ok(n, "PARAM LOAD", r"PARAM load", timeout=4.0)
        log("restored %s muted=%s" % (n, link.set(n, "output.silent", 1, tries=10)))


log("BASELINE start nodes=%s emitters=%s signals=%s" % (",".join(nodes), ",".join(emitters), ",".join(signals)))
try:
    setall({"output.silent": 1, "behavior.call_enabled": 0, "behavior.firefly": 0, "node.radio_log": 0}, nodes)
    for sig, hz, shape, rep, clip in plan():
        log("SIGNAL %s %d Hz" % (sig, hz))
        trace_on(hz)
        if shape is None:
            for k in range(rep):
                log("%s @%d hold %d traces %d/%d" % (sig, hz, k, hold_and_read(sig, hz, "-", k), len(nodes)))
            continue
        for e in emitters:
            setall(dict(shape, **{"behavior.band_range_low_hz": 250, "behavior.band_range_high_hz": hz}), [e])
            setall({"behavior.band_range_low_hz": hz, "output.silent": 0}, [e])
            time.sleep(0.8)
            for k in range(rep):
                rec = ([e] + [c for c in clipnodes if c != e]) if (clip and k == 0) else []
                for c in rec:
                    if not ask_ok(c, "RB CLIP arm ms=%d" % a.clip_ms, r"status=ok"):
                        log("ARMFAIL %s" % c)
                r = ask(e, "RB CALL", 1.5)
                t0 = time.time()
                queued = bool(r and any("queued" in x for x in r))
                time.sleep(max(0.0, a.wait - (time.time() - t0)))
                got = hold_and_read(sig, hz, e, k)
                log("%s @%d %s call %d queued=%s traces %d/%d" % (sig, hz, e, k, queued, got, len(nodes)))
                for c in rec:
                    fetch_clip(c, os.path.join(a.out, "clips", "%s_%d_%s_%s.wav" % (sig, hz, e, c)))
            if not link.set(e, "output.silent", 1, tries=10):
                log("MUTEFAIL %s" % e)
finally:
    restore()
    s.close()
log("BASELINE done")
