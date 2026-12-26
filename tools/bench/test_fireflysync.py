"""Checks fireflysync.py on a made-up field: six nodes, 2 s clock, 30 s in unison, 30 s scattered, 12 s silent,
then unison again. Run: python tools/bench/test_fireflysync.py"""
import csv
import os
import random
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fireflysync  # noqa: E402

FAILS = []


def check(name, ok, detail=""):
    print("%s %s %s" % ("ok  " if ok else "FAIL", name, detail))
    if not ok:
        FAILS.append(name)


def field(d, beat):
    rnd = random.Random(7)
    nodes = ["R%d" % i for i in range(1, 7)]
    rows = []
    t0 = 1000.0
    for k in range(15):  # 0-30 s: unison, +-40 ms
        for n in nodes:
            rows.append((t0 + 2.0 * k + rnd.uniform(-0.04, 0.04), n))
    phase = {n: rnd.uniform(0, 2.0) for n in nodes}
    for k in range(15, 30):  # 30-60 s: each node on its own phase
        for n in nodes:
            rows.append((t0 + 2.0 * k + phase[n], n))
    for k in range(36, 51):  # 72-102 s after a 12 s silence: unison again
        for n in nodes:
            rows.append((t0 + 2.0 * k + rnd.uniform(-0.04, 0.04), n))
    with open(os.path.join(d, "events.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["t", "node", "seq", "node_ms", "kind", "how", "hz", "ref"])
        for i, (t, n) in enumerate(sorted(rows)):
            w.writerow(["%.3f" % t, n, i, int(t * 1000), beat if i else "I", "-", 2750, 0])


def main():
    d = tempfile.mkdtemp()
    field(d, "A")
    before = fireflysync.load_calls(d)  # as images before 2026-12-26 logged the beats
    field(d, "B")
    check("beats read from old and new logs alike", before == fireflysync.load_calls(d) and len(before) == 270)
    lines, s = fireflysync.analyse(d, None, 256.0, 10.0)
    text = "\n".join(lines)
    check("period from the data", abs(s["period_s"] - 2.0) < 0.05, "%.3f" % s["period_s"])
    check("lock at the start", s["lock_s"] is not None and s["lock_s"] < 1.0, str(s["lock_s"]))
    check("first unison about 30 s", 26 <= s["unison_longest_s"] <= 32, "%.1f" % s["unison_longest_s"])
    check("both unison stretches", 54 <= s["unison_total_s"] <= 64, "%.1f" % s["unison_total_s"])
    check("the silence found", 11 <= s["silence_longest_s"] <= 14.5, "%.1f" % s["silence_longest_s"])
    rs = dict(fireflysync.order_r(fireflysync.load_calls(d), s["period_s"], 1000.0 - 0.04, 1102.0, 10.0))
    first = [r for w, r in sorted(rs.items()) if r is not None]
    check("order high in unison", first[0] > 0.95, "%.2f" % first[0])
    check("order lower when scattered", min(first[3:6]) < 0.8, " ".join("%.2f" % r for r in first[3:6]))
    check("silent window shown", "(silent)" in text)
    fireflysync.main([d, "--period", "2000", "--out", os.path.join(d, "sync.txt")])
    check("--out written", os.path.getsize(os.path.join(d, "sync.txt")) > 0)
    print("%d failed" % len(FAILS))
    return 1 if FAILS else 0


if __name__ == "__main__":
    sys.exit(main())
