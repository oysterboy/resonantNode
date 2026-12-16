"""Compare runs (nightreach.py out folders): heard share by steps per pitch, R7 left out; 'extra' = detections
above the calls played (counter rose by more than n: room noise or doubled detections). Usage: cmpruns.py DIR..."""
import json, sys
from collections import defaultdict
sys.path.insert(0, __file__.replace("\\", "/").rsplit("/", 1)[0])
from nightreport import POS, steps

rows = {}
for d in sys.argv[1:]:
    acc = defaultdict(lambda: [0, 0, 0, 0])  # heard, total, directions, extra
    for l in open(d + "/matrices.jsonl", encoding="utf-8"):
        m = json.loads(l)
        if m["caller"] == "R7":
            continue
        for b, v in m["row"].items():
            if not v or b not in POS or b == "R7":
                continue
            k = (m["pitch"], min(steps(m["caller"], b), 3))
            acc[k][0] += min(v[0], m["n"]); acc[k][1] += m["n"]; acc[k][2] += 1; acc[k][3] += max(0, v[0] - m["n"])
    rows[d] = acc
pitches = sorted({k[0] for a in rows.values() for k in a})
for p in pitches:
    print("%d Hz" % p)
    for d, a in rows.items():
        cells = []
        for s in (1, 2, 3):
            h, t, n, x = a[(p, s)]
            cells.append("%3.0f%%" % (100.0 * h / t) if t else "  - ")
        n1 = a[(p, 1)][2]
        extra = sum(a[(p, s)][3] for s in (1, 2, 3))
        print("   %-40s %s   (1-step directions %2d, extra %d)" % (d.split("/")[-1], " / ".join(cells), n1, extra))
