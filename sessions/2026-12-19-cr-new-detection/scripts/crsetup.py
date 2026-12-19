"""Call and response setups on the new detection (owner 2026-12-19): each node back on its stored params (the short
call, minimums 30/30, B, its onset table), then only the behavior values that make the setup, live, nothing saved.
The full tryout presets are not sent: they would put back the long call, max 450 and min 70.

usage: crsetup.py <port> <setup> [--nodes R1,...] [--unmute]      setups: stored, one, two, three, mute
  stored  the stored state as is: range 1850-3150 on a 50 Hz grid, bases drifting (the fine shifting)
  one     tryout-b-rc4's behavior: everyone on 3000 Hz, chain 30, spread 500, start 25 %, plateau 15 %
  two     tryout-g-rc3's behavior: two pitches, 2500 and 2750 Hz (base step 250), widen 3, chain 50
  three   tryout-f-rc4's behavior: three pitches, 2500 / 2750 / 3000 Hz, widen 3, chain 50
  mute    output.silent 1 on every node
"""
import argparse, re, time
import serial

COMMON = {"behavior.answer_reach_hz": 125, "behavior.call_blocked_after_heard_ms": 20000, "behavior.hold_off_pct": 0}
SETUPS = {
    "stored": {},
    "one": dict(COMMON, **{"behavior.answer_spread_ms": 500, "behavior.band_range_high_hz": 3000,
                           "behavior.band_range_low_hz": 3000, "behavior.chain_length": 30,
                           "behavior.plateau_pct": 15, "behavior.start_chance_pct": 25}),
    "two": dict(COMMON, **{"behavior.band_range_high_hz": 2750, "behavior.band_range_low_hz": 2500,
                           "behavior.base_step_hz": 250, "behavior.call_after_silence_ms": 20000,
                           "behavior.call_after_silence_spread_ms": 5000, "behavior.chain_length": 50,
                           "behavior.listen_widen_bins": 3}),
    "three": dict(COMMON, **{"behavior.band_range_high_hz": 3000, "behavior.band_range_low_hz": 2500,
                             "behavior.base_step_hz": 250, "behavior.call_after_silence_ms": 20000,
                             "behavior.call_after_silence_spread_ms": 5000, "behavior.chain_length": 50,
                             "behavior.listen_widen_bins": 3}),
}
ap = argparse.ArgumentParser()
ap.add_argument("port")
ap.add_argument("setup", choices=list(SETUPS) + ["mute"])
ap.add_argument("--nodes", default="R1,R2,R3,R4,R5,R6,R7,R8,R9,R10,R11,R12")
ap.add_argument("--unmute", action="store_true")
ap.add_argument("--extra", default="", help="more live values, a=b,c=d (e.g. the long call)")
a = ap.parse_args()
s = serial.Serial(); s.port, s.baudrate, s.timeout = a.port, 115200, 0.1; s.dtr = s.rts = False; s.open()
time.sleep(0.3); s.read(65536)


def ask(node, line, timeout=3.0, tries=3, ok=r"status=ok"):
    for _ in range(tries):
        s.read(65536)
        s.write(("NET %s %s\n" % (node, line)).encode())
        end, buf = time.time() + timeout, ""
        while time.time() < end:
            buf += s.read(65536).decode(errors="replace")
            if re.search(r"reply from=%s seq=\d+ done parts" % node, buf):
                break
        if re.search(ok, buf):
            return True
    return False


bad = []
for n in a.nodes.split(","):
    if a.setup == "mute":
        ok = ask(n, "PARAM SET output.silent 1")
    else:
        ok = ask(n, "PARAM SET output.silent 1") and ask(n, "PARAM LOAD", 5.0, ok=r"PARAM load stored=")
        ok = ok and ask(n, "PARAM SET output.silent 1")
        extra = dict(kv.split("=", 1) for kv in a.extra.split(",") if kv)
        for path, value in list(SETUPS[a.setup].items()) + list(extra.items()):
            ok = ask(n, "PARAM SET %s %s" % (path, value)) and ok
    print("%s %s" % (n, "ok" if ok else "FAILED"), flush=True)
    if not ok:
        bad.append(n)
if a.unmute and a.setup != "mute":
    time.sleep(1.0)
    for n in a.nodes.split(","):  # one by one, a second apart: no all-node unison start
        ask(n, "PARAM SET output.silent 0")
        time.sleep(1.0)
    print("unmuted", flush=True)
print("setup=%s failed=%s" % (a.setup, ",".join(bad) or "-"))
