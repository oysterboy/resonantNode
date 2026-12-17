"""Room capture by radio (owner 2026-12-17: a map of the room's echo, the own call and the neighbours' calls, with
nobody at the boards). Needs the Node image with RB TRACE / RB CLIP (7fb8bb77 or later; docs/notes_manual.md,
"Room capture by radio").

Per pitch: every node muted, idle calls off, band pinned to the pitch, RB TRACE on at the pitch. Each caller in turn
is unmuted and plays --calls RB CALLs; after each one every node freezes the same moment (one broadcast
`RB TRACE hold`) and is read one by one (traces.jsonl: per node 8 ms windows, broadband and at the pitch, 2 x dB).
On a caller's first call the caller itself (own call) and the --clip nodes record a raw clip, fetched afterwards
into <out>/clips/<pitch>_<caller>_<node>.wav (16-bit PCM from mu-law). Ends with PARAM LOAD and mute on every node.

  python roomcap.py COM14 --out room_2026-12-17 --pitches 2000,3000 --clip R8 --skip R1,R7
"""
import argparse
import base64
import datetime as dt
import json
import os
import re
import struct
import time
import wave

import serial

ap = argparse.ArgumentParser()
ap.add_argument("port")
ap.add_argument("--out", required=True)
ap.add_argument("--pitches", default="2000,3000")
ap.add_argument("--nodes", default="R2,R3,R4,R5,R6,R7,R8,R9,R10,R11,R12")
ap.add_argument("--skip", default="R1,R7")
ap.add_argument("--callers", default="", help="default: every node")
ap.add_argument("--calls", type=int, default=2)
ap.add_argument("--clip", default="R8", help="nodes that record a clip of every caller's first call (own call always)")
ap.add_argument("--clip-ms", type=int, default=1500)
ap.add_argument("--hold-ms", type=int, default=2600)
ap.add_argument("--wait", type=float, default=0.9, help="s from the RB CALL reply to the trace hold (2026-12-17: at 1.7 s with 1.8 s held, the call had begun before the first window)")
a = ap.parse_args()
os.makedirs(os.path.join(a.out, "clips"), exist_ok=True)
skip = set(a.skip.split(","))
nodes = [n for n in a.nodes.split(",") if n not in skip]
callers = [n for n in (a.callers.split(",") if a.callers else nodes) if n not in skip]
clipnodes = [n for n in a.clip.split(",") if n and n not in skip]

s = serial.Serial()
s.port, s.baudrate, s.timeout = a.port, 115200, 0.05
s.dtr = s.rts = False  # opening with DTR resets the gateway
s.open()
events = open(os.path.join(a.out, "events.log"), "a", encoding="utf-8")
traces = open(os.path.join(a.out, "traces.jsonl"), "a", encoding="utf-8")


def log(t):
    line = "%s %s" % (dt.datetime.now().strftime("%Y-%m-%d %H:%M:%S"), t)
    print(line, flush=True)
    events.write(line + "\n")
    events.flush()


def ask(node, line, timeout=3.0):
    """One command to one node; its reply lines (without the gateway prefix), or None."""
    s.read(65536)
    s.write(("NET %s %s\n" % (node, line)).encode())
    end, buf = time.time() + timeout, ""
    while time.time() < end:
        buf += s.read(65536).decode(errors="replace")
        if re.search(r"reply from=%s seq=\d+ done parts" % node, buf):
            return [m.group(1) for m in re.finditer(r"reply from=%s seq=\d+ part=\d+ (.*)" % node, buf)]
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
    v = ((mant << 3) + 0x84) << exp
    v -= 0x84
    return -v if sign else v


def fetch_clip(node, path):
    st = ask_ok(node, "RB CLIP status", r"len=")
    total = int(re.search(r"len=(\d+)", " ".join(st)).group(1)) if st else 0
    rate = int(re.search(r"rate=(\d+)", " ".join(st)).group(1)) if st else 16000
    peak = re.search(r"peak=(\d+)", " ".join(st)).group(1) if st else "?"
    data = bytearray(total)
    have = 0
    off = 0
    while off < total:
        r = ask_ok(node, "RB CLIP get off=%d len=1440" % off, r"RB CLIP got", tries=4, timeout=6.0)
        if not r:
            log("CLIPFAIL %s off=%d" % (node, off))
            off += 1440
            continue
        for x in r:
            m = re.match(r"RBC (\d+) (\S+)", x)
            if m:
                chunk = base64.b64decode(m.group(2))
                o = int(m.group(1))
                data[o:o + len(chunk)] = chunk
                have += len(chunk)
        off += 1440
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(rate)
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


def prepare(pitch):
    for n in nodes:
        for path, value in (("node.radio_log", 0), ("output.silent", 1), ("behavior.call_enabled", 0),
                            ("behavior.band_range_low_hz", 250), ("behavior.band_range_high_hz", pitch),
                            ("behavior.band_range_low_hz", pitch)):
            if not ask_ok(n, "PARAM SET %s %s" % (path, value), r"status=ok"):
                log("SETFAIL %s %s=%s" % (n, path, value))
        if not ask_ok(n, "RB TRACE on hz=%d windows=375" % pitch, r"status=ok"):
            log("TRACEFAIL %s" % n)


def restore():
    log("RESTORE: trace off, clip free, PARAM LOAD, mute")
    for n in nodes:
        ask(n, "RB TRACE off")
        ask(n, "RB CLIP free")
        ask_ok(n, "PARAM LOAD", r"PARAM load", timeout=4.0)
        ok = ask_ok(n, "PARAM SET output.silent 1", r"status=ok", tries=10)
        log("restored %s muted=%s" % (n, bool(ok)))


try:
    for pitch in [int(p) for p in a.pitches.split(",")]:
        log("PITCH %d nodes=%s" % (pitch, ",".join(nodes)))
        prepare(pitch)
        for caller in callers:
            if not ask_ok(caller, "PARAM SET output.silent 0", r"status=ok"):
                log("UNMUTEFAIL %s" % caller)
                continue
            time.sleep(0.8)
            for k in range(a.calls):
                rec = ([caller] + [c for c in clipnodes if c != caller]) if k == 0 else []
                for c in rec:
                    if not ask_ok(c, "RB CLIP arm ms=%d" % a.clip_ms, r"status=ok"):
                        log("ARMFAIL %s" % c)
                r = ask(caller, "RB CALL", 1.5)
                t0 = time.time()
                queued = bool(r and any("queued" in x for x in r))
                time.sleep(max(0.0, a.wait - (time.time() - t0)))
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
                    traces.write(json.dumps({"t": time.time(), "pitch": pitch, "caller": caller, "k": k, "node": n,
                                             "queued": queued, "win_ms": 8, "bb": bb, "tone": tone}) + "\n")
                    got += 1
                traces.flush()
                log("%s @%d call %d queued=%s traces %d/%d" % (caller, pitch, k, queued, got, len(nodes)))
                for c in rec:
                    fetch_clip(c, os.path.join(a.out, "clips", "%d_%s_%s.wav" % (pitch, caller, c)))
            if not ask_ok(caller, "PARAM SET output.silent 1", r"status=ok", tries=10):
                log("MUTEFAIL %s" % caller)
finally:
    restore()
    s.close()
