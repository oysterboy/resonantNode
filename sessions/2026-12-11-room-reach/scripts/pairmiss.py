"""Per run: neighbour pairs heard on fewer than all calls, and 3+-step pairs heard at all (caller->listener heard/n).
Usage: pairmiss.py DIR..."""
import json, sys
sys.path.insert(0, __file__.replace("\\", "/").rsplit("/", 1)[0])
from nightreport import POS, steps
for d in sys.argv[1:]:
    miss, far = [], []
    for l in open(d + "/matrices.jsonl", encoding="utf-8"):
        m = json.loads(l)
        for b, v in m["row"].items():
            if not v or b not in POS or "R7" in (b, m["caller"]):
                continue
            s, h = steps(m["caller"], b), min(v[0], m["n"])
            if s == 1 and h < m["n"]:
                miss.append(f"{m['caller']}->{b} {h}/{m['n']}")
            if s >= 3 and h:
                far.append(f"{m['caller']}->{b} {h}/{m['n']}")
    print(d, "\n  neighbours short:", ", ".join(miss) or "-", "\n  3+ heard:", ", ".join(far) or "-")
