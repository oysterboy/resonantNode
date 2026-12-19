"""Call and response setups on the new detection (owner 2026-12-19): each node back on its stored params (the short
call, minimums 30/30, B, its onset table), then only the behavior values that make the setup, live, nothing saved.
The full tryout presets are not sent: they would put back the long call, max 450 and min 70.

usage: crsetup.py <port> <setup> [--nodes R1,...] [--unmute] [--rounds 3] [--log f]     setups: stored, one, two, three, mute
  stored  the stored state as is: range 1850-3150 on a 50 Hz grid, bases drifting (the fine shifting)
  one     tryout-b-rc4's behavior: everyone on 3000 Hz, chain 30, spread 500, start 25 %, plateau 15 %
  two     tryout-g-rc3's behavior: two pitches, 2500 and 2750 Hz (base step 250), widen 3, chain 50
  three   tryout-f-rc4's behavior: three pitches, 2500 / 2750 / 3000 Hz, widen 3, chain 50
  mute    output.silent 1 on every node

Values go through tools/bench/netparams.py: each reply matched to its own path, every value read back with PARAM GET
and sent again when it differs or got no answer, up to --rounds times. A node not confirmed stays muted. Every line
sent and every reply goes to the log.
"""
import argparse, os, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
# The shared param exchange in the main checkout (tools/bench/netparams.py); bench/ is a worktree inside it.
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "..", "tools", "bench"))
import netparams  # noqa: E402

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
ap.add_argument("--rounds", type=int, default=3, help="read-back rounds: values a node does not report are sent again")
ap.add_argument("--log", default="", help="log file (default: setup_<setup>_<date-time>.log next to scripts/)")
a = ap.parse_args()
logpath = a.log or os.path.join(os.path.dirname(HERE), "setup_%s_%s.log" % (a.setup, time.strftime("%Y-%m-%d-%H%M%S")))
log = open(logpath, "a", encoding="utf-8")
link = netparams.Link(netparams.open_port(a.port), radio=True, log=log)
link.note("crsetup %s nodes=%s unmute=%s extra=%s" % (a.setup, a.nodes, a.unmute, a.extra))
extra = dict(kv.split("=", 1) for kv in a.extra.split(",") if kv)
bad = []
for n in a.nodes.split(","):
    values = {"output.silent": 1}
    if a.setup != "mute":
        link.set(n, "output.silent", 1)
        if not link.load(n):
            link.note("%s PARAM LOAD not confirmed" % n)
        values.update(SETUPS[a.setup])
        values.update(extra)
    wrong = link.apply(n, values, a.rounds)
    print("%s %s" % (n, "ok" if not wrong else "FAILED " + netparams.describe(wrong, values)), flush=True)
    if wrong:
        bad.append(n)
if a.unmute and a.setup != "mute":
    time.sleep(1.0)
    for n in a.nodes.split(","):  # one by one, a second apart: no all-node unison start
        if n in bad:
            link.note("%s left muted: setup incomplete" % n)
            continue
        if not link.set(n, "output.silent", 0):
            print("%s unmute not confirmed" % n, flush=True)
        time.sleep(1.0)
    print("unmuted (not: %s)" % (",".join(bad) or "-"), flush=True)
print("setup=%s failed=%s log=%s" % (a.setup, ",".join(bad) or "-", logpath))
link.note("done failed=%s" % (",".join(bad) or "-"))
