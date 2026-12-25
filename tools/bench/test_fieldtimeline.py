"""Checks fieldtimeline.py's record on a fake node that reboots while it is recorded: its events before and after must
land where they happened on the PC's clock. Run: python tools/bench/test_fieldtimeline.py (about 5 s)"""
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


def main():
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
    sys.exit(0 if ok and counted else 1)


if __name__ == "__main__":
    main()
