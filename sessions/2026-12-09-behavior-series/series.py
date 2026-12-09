"""Run behavior experiments one after another: per experiment the baseline values, then its own changes, fresh random
seeds, then a field timeline recording. usage: series.py [names...]  (default: all, in order)"""
import random, re, subprocess, sys, time
import serial

REPO = r"c:\+ DATA\Nodes\resonantNode"
PY = r"C:\Users\admin\.platformio\penv\Scripts\python.exe"
NODES = ["R1", "R2", "R3", "R4", "R5", "R6", "R7"]
BASE = {  # tryout_chirp_rc1 on 2000-3000 (the preset itself was applied before the series)
    "behavior.band_range_low_hz": 2000, "behavior.band_range_high_hz": 3000, "behavior.chain_length": 50,
    "behavior.start_chance_pct": 85, "behavior.answer_spread_ms": 1000, "behavior.listen_widen_bins": 1,
    "behavior.answer_reach_hz": 0, "behavior.hold_off_pct": 0, "behavior.drift_step_hz": 50, "behavior.spread_shrinks": 1,
}
EXPERIMENTS = [
    ("start100", {"behavior.start_chance_pct": 100}, 20),
    ("chain200", {"behavior.chain_length": 200}, 20),
    ("spread3000", {"behavior.answer_spread_ms": 3000}, 20),
    ("holdoff", {"behavior.answer_spread_ms": 3000, "behavior.hold_off_pct": 100}, 20),
    ("countwide", {"behavior.listen_widen_bins": 3, "behavior.answer_reach_hz": 125}, 30),
    ("widen0", {"behavior.listen_widen_bins": 0}, 30),
    ("holdoff-flat", {"behavior.answer_spread_ms": 3000, "behavior.hold_off_pct": 100, "behavior.spread_shrinks": 0}, 20),
    ("spread3000-flat", {"behavior.answer_spread_ms": 3000, "behavior.spread_shrinks": 0}, 20),
]


def send(s, node, cmd, tries=4):
    for _ in range(tries):
        s.reset_input_buffer()
        s.write(("NET %s %s\n" % (node, cmd)).encode())
        buf, stop = b"", time.time() + 2.5
        while time.time() < stop:
            buf += s.read(4096)
            if b"status=" in buf and (b"reply from=%s" % node.encode()) in buf:
                break
        if re.search(rb"reply from=" + node.encode() + rb" .*status=ok", buf):
            return True
    return False


def say(text):
    print(time.strftime("%H:%M:%S ") + text, flush=True)


names = sys.argv[1:] or [e[0] for e in EXPERIMENTS]
for name, changes, minutes in [e for e in EXPERIMENTS if e[0] in names]:
    s = serial.Serial()
    s.port, s.baudrate, s.timeout = "COM12", 115200, 0.05
    s.dtr = False
    s.rts = False
    s.open()
    values = dict(BASE)
    values.update(changes)
    failed = []
    for n in NODES:
        for path, v in values.items():
            if not send(s, n, "PARAM SET %s %s" % (path, v)):
                failed.append("%s %s" % (n, path))
        if not send(s, n, "PARAM SET output.hop_rotation %d" % random.randrange(1024)):
            failed.append("%s seed" % n)
    s.close()
    say("%s: %s%s" % (name, " ".join("%s=%s" % kv for kv in changes.items()),
                      ("  FAILED " + ", ".join(failed)) if failed else ""))
    out = r"bench\sessions\2026-12-08-timeline-%s" % name
    subprocess.run([PY, r"tools\bench\fieldtimeline.py", "record", "--gateway", "E0=COM12", "--nodes", ",".join(NODES),
                    "--minutes", str(minutes), "--out", out], cwd=REPO)
    say("%s done" % name)
