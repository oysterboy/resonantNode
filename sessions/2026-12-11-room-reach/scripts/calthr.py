"""Per-listener onset threshold from a calibration matrix (nightreach.py --reasons P --reasons-m 20): every listener
logs 'RB level peak=' once a second while a caller plays. Per pair the call peaks are the per-second peaks above
noise (> 300), the loudest 16 (one per call). Per listener: the quietest neighbour call (10th percentile of each 1-step pair, then the minimum) against
the loudest call from 3+ steps (90th percentile). Writes {node: {detection.scalar_onset_threshold, ..._release_threshold}}
with the threshold midway between the two, at most margin x the quietest neighbour, release at the same ratio as before (1500/2000).
Usage: calthr.py CAL_DIR OUT.json [margin=0.7]"""
import json, re, sys, statistics as st
from collections import defaultdict
sys.path.insert(0, __file__.replace("\\", "/").rsplit("/", 1)[0])
from nightreport import steps

d, out = sys.argv[1], sys.argv[2]
margin = float(sys.argv[3]) if len(sys.argv) > 3 else 0.7
pk = defaultdict(list)
onset0 = release0 = None
for line in open(d + "/reasons.log", encoding="utf-8"):
    m = re.match(r"\S+ \S+ (\d+) (R\d+) (R\d+) RB level peak=(\d+) onset=(\d+) release=(\d+)", line)
    if m and int(m.group(4)) > 300:
        pk[(m.group(2), m.group(3))].append(int(m.group(4)))
        onset0, release0 = int(m.group(5)), int(m.group(6))
CALLS = 16  # 8 calls x 2 passes: each call peaks in one 1 s window, the next window holds its tail
for k in pk:
    pk[k] = sorted(pk[k], reverse=True)[:CALLS]
q = lambda v, f: sorted(v)[min(len(v) - 1, int(len(v) * f))]
listeners = sorted({b for _, b in pk}, key=lambda x: int(x[1:]))
res = {}
print("listener  quietest neighbour (p10)  loudest 2-step (p90)  loudest 3+ (p90)  -> threshold  3+ calls over it")
for b in listeners:
    near = [q(v, 0.1) for (c, x), v in pk.items() if x == b and steps(c, b) == 1]
    two = [q(v, 0.9) for (c, x), v in pk.items() if x == b and steps(c, b) == 2]
    far_all = [p for (c, x), v in pk.items() if x == b and steps(c, b) >= 3 for p in v]
    far = [q(v, 0.9) for (c, x), v in pk.items() if x == b and steps(c, b) >= 3]
    if not near:
        continue
    lo, hi = min(near), (max(far) if far else 0)
    # midway between the quietest neighbour and the loudest far call when they separate, never above margin x the
    # quietest neighbour (a neighbour call must still clear onset with room to spare), never under the shared onset
    thr = max(onset0, int(min(lo * margin, (lo + hi) / 2) if lo > hi else lo * margin))
    over = sum(1 for p in far_all if p >= thr) / len(far_all) if far_all else 0
    print(f"  {b:4s}  {min(near):8d}  {max(two) if two else 0:8d}  {max(far) if far else 0:8d}   -> {thr:6d}   {over:4.0%}")
    res[b] = {"detection.scalar_onset_threshold": thr,
              "detection.scalar_release_threshold": int(thr * release0 / onset0)}
json.dump(res, open(out, "w"), indent=1)
