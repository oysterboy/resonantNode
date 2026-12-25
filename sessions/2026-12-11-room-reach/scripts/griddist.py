"""Who-hears-whom rows from reach.py output, sorted by distance in the room layout (layout.txt, 2026-12-11).
Geometry (owner, 2026-12-25): R2-R1 and R2-R3 are 1.9 m with R5 in the middle, so column and row step are both 0.95 m.
The grid_by_distance_*.txt files written before that day used 1.645 m rows: their metres and distance bands are too long.
Usage: griddist.py RUN_OUT
"""
import math
import re
import sys

A, B = 0.95, 0.95
POS = {"R2": (0, 0), "R1": (2, 0), "R5": (1, 1), "R3": (0, 2), "R4": (2, 2), "R8": (1, 3),
       "R7": (0, 4), "R6": (2, 4), "R11": (1, 5), "R9": (0, 6), "R10": (2, 6), "R12": (1, 7)}


def dist(a, b):
    (x1, y1), (x2, y2) = POS[a], POS[b]
    return math.hypot((x1 - x2) * A, (y1 - y2) * B)


rows = {}
for line in open(sys.argv[1], encoding="utf-8"):
    m = re.match(r"(R\d+) called (\d+) x: (.*)", line)
    if not m:
        continue
    caller, n = m.group(1), int(m.group(2))
    cells = {}
    for c in re.finditer(r"(R\d+) (?:(\d+)/\d+ \(mean (\d+)\)|no reading)", m.group(3)):
        cells[c.group(1)] = (int(c.group(2)), int(c.group(3))) if c.group(2) else None
    rows[caller] = (n, cells)

if not rows:
    print("no caller rows yet")
    sys.exit(0)

# 1) per caller, listeners nearest first
for caller, (n, cells) in rows.items():
    parts = []
    for b in sorted(cells, key=lambda b: dist(caller, b)):
        v = cells[b]
        parts.append("%s %.1fm %s" % (b, dist(caller, b), ("%d/%d" % (v[0], n)) if v else "?"))
    print("%-4s -> %s" % (caller, "  ".join(parts)))

# 2) all pairs pooled by distance band
print()
bands = [(0, 2.0, "up to 1.9 m"), (2.0, 3.5, "2-3.5 m"), (3.5, 5.5, "3.5-5.5 m"), (5.5, 99, "> 5.5 m")]
for lo, hi, name in bands:
    heard = tot = pairs = zero = 0
    for caller, (n, cells) in rows.items():
        for b, v in cells.items():
            if v and lo <= dist(caller, b) < hi:
                heard += v[0]
                tot += n
                pairs += 1
                zero += v[0] == 0
    if tot:
        print("%-22s %3d pairs  heard %4d/%-4d = %3.0f%%  pairs with 0: %d" % (name, pairs, heard, tot, 100.0 * heard / tot,
                                                                            zero))
