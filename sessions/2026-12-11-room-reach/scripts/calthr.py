"""Per-listener onset threshold from a calibration matrix (nightreach.py --reasons P --reasons-m 20): every listener
logs 'RB level peak=' once a second while a caller plays. Per pair the call peaks are the per-second peaks above
noise (> 300), the loudest 16 (one per call). Per listener: the quietest neighbour pair (the median call of each 1-step pair, then the minimum) against
the loudest call from 3+ steps (90th percentile). Writes {node: {detection.scalar_onset_threshold, ..._release_threshold}}
with the threshold midway between the two, at most margin x the quietest neighbour, release at the same ratio as before (1500/2000).
A pair's median, not its 10th percentile: calls of one pair repeat within about 1 %, but a run can catch a few cut or
split calls (cal3, R12 -> R9: 2951 / 2324 / 501 among 5100s), and the 10th percentile let one of them set the
threshold (notes.md, "Does a calibration repeat?"). A pair with fewer than 16 calls or its 10th percentile over 2 dB
under its median is flagged: measure it again rather than trust it.
With --held the rule reads held= (the level a call held for the detector's coverage time, firmware 01d3e3f0) instead
of peak=, for neighbours and far callers alike (short-call notes, "The held level").
Usage: calthr.py CAL_DIR OUT.json [margin=0.7] [--held] [--one-pass]"""
import json, math, re, sys, statistics as st
from collections import defaultdict
sys.path.insert(0, __file__.replace("\\", "/").rsplit("/", 1)[0])
from nightreport import steps

HELD = "--held" in sys.argv
ONE_PASS = "--one-pass" in sys.argv  # 8 calls per pair, not 16
argv = [x for x in sys.argv if x not in ("--held", "--one-pass")]
d, out = argv[1], argv[2]
margin = float(argv[3]) if len(argv) > 3 else 0.7
pk = defaultdict(list)
onset0 = release0 = None
for line in open(d + "/reasons.log", encoding="utf-8"):
    m = re.match(r"\S+ \S+ (\d+) (R\d+) (R\d+) RB level peak=(\d+) onset=(\d+) release=(\d+)", line)
    if m and int(m.group(4)) > 300:
        h = re.search(r" held=(\d+)", line) if HELD else None
        if HELD and (not h or int(h.group(1)) <= 300):
            continue
        pk[(m.group(2), m.group(3))].append(int(h.group(1)) if HELD else int(m.group(4)))
        onset0, release0 = int(m.group(5)), int(m.group(6))
CALLS = 8 if ONE_PASS else 16  # 8 calls x 2 passes: each call peaks in one 1 s window, the next window holds its tail
for k in pk:
    pk[k] = sorted(pk[k], reverse=True)[:CALLS]
q = lambda v, f: sorted(v)[min(len(v) - 1, int(len(v) * f))]
listeners = sorted({b for _, b in pk}, key=lambda x: int(x[1:]))
res = {}
for (c, b), v in sorted(pk.items()):
    if steps(c, b) == 1 and (len(v) < CALLS or 20 * math.log10(q(v, 0.5) / max(q(v, 0.1), 1)) > 2):
        print(f"  FLAG {c}->{b}: {len(v)} calls, median {q(v, 0.5)}, p10 {q(v, 0.1)}, quietest {min(v)}")
print("listener  quietest neighbour (median)  loudest 2-step (p90)  loudest 3+ (p90)  -> threshold  3+ calls over it")
for b in listeners:
    near = [q(v, 0.5) for (c, x), v in pk.items() if x == b and steps(c, b) == 1]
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
