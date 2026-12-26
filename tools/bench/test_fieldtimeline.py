"""Checks fieldtimeline.py: the kinds of call in the report, and record on a fake node that reboots while it is recorded: its events before and after must
land where they happened on the PC's clock.
Run: python tools/bench/test_fieldtimeline.py (about 5 s)"""
import argparse
import csv
import os
import sys
import tempfile
import time
import types

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fieldtimeline  # noqa: E402

T0 = time.time()
REBOOT_S = 1.5
UP_BEFORE_S = 1000.0
# (seconds after T0, node's boot: 0 before the reboot, 1 after)
EVENTS = [(0.5, 0), (1.2, 0), (1.9, 1), (2.6, 1)]


class FakeSerial:
    """One node, R1: up for UP_BEFORE_S at T0, rebooted at REBOOT_S; its clock and event count start over."""

    def __init__(self):
        self.out = b""

    def open(self):
        pass

    def close(self):
        pass

    def reset_input_buffer(self):
        self.out = b""

    def read(self, _n):
        data, self.out = self.out, b""
        if not data:
            time.sleep(0.01)
        return data

    def write(self, data):
        frm = int(data.split()[4])
        t = time.time() - T0
        boot = 1 if t >= REBOOT_S else 0
        clock = (lambda x: int((x - REBOOT_S) * 1000)) if boot else (lambda x: int((x + UP_BEFORE_S) * 1000))
        first = 1 if boot else 50  # before the reboot the node had already logged events
        log = [(first + i, clock(x)) for i, x in enumerate(x for x, b in EVENTS if b == boot and x <= t)]
        send = [e for e in log if e[0] >= frm]
        lines = ["RB EVENTS node=R1 now=%d from=%d oldest=%d next=%d count=%d"
                 % (clock(t), frm, first, first + len(log), len(send))]
        lines += ["EV %d,%d,I,-,2750,0;" % e for e in send]
        self.out = ("".join("NET reply from=R1 seq=1 part=0 %s\n" % x for x in lines)
                    + "NET reply from=R1 seq=1 done parts=1\n").encode()


def check_kinds():
    """Beats every 2 s must not join the chains around them; an old log without beats reads as before."""
    def row(t, node, kind, ref=0):
        return dict(zip(fieldtimeline.FIELDS, [t, node, 1, int(t * 1000), kind, "-", 2750, ref]))

    def reported(rows):
        d = tempfile.mkdtemp()
        with open(os.path.join(d, "events.csv"), "w", newline="", encoding="utf-8") as f:
            w = csv.DictWriter(f, fieldtimeline.FIELDS)
            w.writeheader()
            w.writerows(rows)
        fieldtimeline.report(d)
        with open(os.path.join(d, "report.txt"), encoding="utf-8") as f:
            return f.read()

    calls = [row(10, "R1", "I"), row(10.5, "R2", "A", 2750), row(30, "R2", "C")]
    beats = [row(2.0 * i, n, "B") for i in range(20) for n in ("R1", "R2")]
    old, new = reported(calls), reported(sorted(calls + beats, key=lambda r: r["t"]))
    m = fieldtimeline.metrics(sorted(calls + beats, key=lambda r: r["t"]), 3.0, {})
    return [("two chains, one answer, with beats or without",
             all("3 calls (1 idle, 1 answers)" in t and "< 3.0 s apart): 2;" in t for t in (old, new))),
            ("beats counted on their own", "40 firefly beats" in new and "R1: idle 1, answers 0, beats 20," in new),
            ("no beats line without beats", "beats" not in old),
            ("operator calls named", "R2: idle 0, answers 1, operator 1," in old),
            ("compare: beats apart from calls", abs(m["beats/min"] * m["minutes"] - 40) < 1e-6
             and abs(m["calls/min"] * m["minutes"] - 3) < 1e-6)]


def main():
    kinds = check_kinds()
    for name, good in kinds:
        print("%s %s" % ("ok  " if good else "FAIL", name))
    sys.modules["serial"] = types.SimpleNamespace(Serial=FakeSerial)
    d = tempfile.mkdtemp()
    fieldtimeline.record(argparse.Namespace(nodes="R1", out=d, gateway="E0=x", minutes=3.5 / 60, wait=0.5,
                                            quiet_every=0.05, backlog=True, gap=3.0))
    with open(os.path.join(d, "events.csv"), encoding="utf-8") as f:
        got = [float(r["t"]) - T0 for r in csv.DictReader(f)]
    want = [x for x, _ in EVENTS]
    ok = len(got) == len(want) and all(abs(g - w) < 0.1 for g, w in zip(got, want))
    print("%s events across a reboot: %s, expected %s" % ("ok  " if ok else "FAIL", ["%.2f" % g for g in got], want))
    with open(os.path.join(d, "record.txt"), encoding="utf-8") as f:
        counted = "reboots=1 " in f.read()
    print("%s the reboot is counted in record.txt" % ("ok  " if counted else "FAIL"))
    sys.exit(0 if ok and counted and all(good for _, good in kinds) else 1)


if __name__ == "__main__":
    main()
