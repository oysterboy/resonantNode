"""Research, 2026-12-18: can a listener find its own threshold without knowing the layout? From calibration runs
(RB level peak= per second, top 16 per pair = one per call), each pair's level is the median of its calls. Three
thresholds per listener, each judged on the same calls (in-sample, as calthr.py):
  layout   calthr.py's rule: knows which callers are 1 / 3+ steps away
  rank-k   knows only k = its number of neighbours in the run: threshold midway (geometric) between its k-th and
           (k+1)-th loudest caller, at most 0.9 x the k-th caller's p10
  gap      knows nothing: threshold in the widest level gap (dB) among its loudest callers (between rank 1 and 5)
Usage: ranktest.py RUN_DIR..."""
import re, sys, math
from collections import defaultdict
sys.path.insert(0, __file__.replace("\\", "/").rsplit("/", 1)[0])
from nightreport import steps

q = lambda v, f: sorted(v)[min(len(v) - 1, int(len(v) * f))]
med = lambda v: sorted(v)[len(v) // 2]


def judge(calls, b, thr):
    out = {}
    for name, test in (("n1", lambda s: s == 1), ("n2", lambda s: s == 2), ("n3", lambda s: s >= 3)):
        v = [p for (c, x), ps in calls.items() if x == b and test(steps(c, b)) for p in ps]
        out[name] = (sum(p > thr for p in v), len(v))
    return out


for d in sys.argv[1:]:
    pk = defaultdict(list)
    for line in open(d + "/reasons.log", encoding="utf-8"):
        m = re.match(r"\S+ \S+ (\d+) (R\d+) (R\d+) RB level peak=(\d+) onset=(\d+)", line)
        if m and int(m.group(4)) > 300:
            pk[(m.group(2), m.group(3))].append(int(m.group(4)))
    for k in pk:
        pk[k] = sorted(pk[k], reverse=True)[:16]
    listeners = sorted({b for _, b in pk}, key=lambda x: int(x[1:]))
    tot = {r: defaultdict(lambda: [0, 0]) for r in ("layout", "rank-k", "gap")}
    hits_k = hits_all = 0
    print("\n==", d)
    print("listener  k  top-k true  rank of each neighbour   | gap picks k=")
    for b in listeners:
        callers = sorted(((med(v), c) for (c, x), v in pk.items() if x == b), reverse=True)
        nb = [c for _, c in callers if steps(c, b) == 1]
        k = len(nb)
        if k == 0 or len(callers) <= k:
            continue
        top = [c for _, c in callers[:k]]
        true = sum(c in nb for c in top)
        hits_k += true
        hits_all += k
        ranks = [i + 1 for i, (_, c) in enumerate(callers) if c in nb]
        # layout rule (calthr.py)
        near = [q(v, 0.1) for (c, x), v in pk.items() if x == b and steps(c, b) == 1]
        far = [q(v, 0.9) for (c, x), v in pk.items() if x == b and steps(c, b) >= 3]
        lo, hi = min(near), (max(far) if far else 0)
        t_lay = max(2000, min(lo * 0.9, (lo + hi) / 2) if lo > hi else lo * 0.9)
        # rank-k
        kth = callers[k - 1][1]
        t_rank = max(2000, min(0.9 * q(pk[(kth, b)], 0.1), math.sqrt(callers[k - 1][0] * callers[k][0])))
        # gap: widest dB step between consecutive callers among ranks 1..5
        lv = [l for l, _ in callers]
        gaps = [(20 * math.log10(lv[i] / lv[i + 1]), i) for i in range(min(5, len(lv) - 1))]
        g, gi = max(gaps)
        gk = gi + 1
        gth = callers[gk - 1][1]
        t_gap = max(2000, min(0.9 * q(pk[(gth, b)], 0.1), math.sqrt(lv[gi] * lv[gi + 1])))
        for r, t in (("layout", t_lay), ("rank-k", t_rank), ("gap", t_gap)):
            for key, (h, n) in judge(pk, b, t).items():
                tot[r][key][0] += h
                tot[r][key][1] += n
        print(f"  {b:4s}  {k}   {true}/{k}     {str(ranks):22s}   | {gk} ({g:.1f} dB)")
    print(f"  neighbours among each listener's k loudest: {hits_k}/{hits_all} = {hits_k / hits_all:.0%}")
    print("  heard (calls over threshold)   1 step   2 steps   3+ steps")
    for r in tot:
        f = lambda key: tot[r][key][0] / tot[r][key][1] if tot[r][key][1] else 0
        print(f"    {r:7s}                       {f('n1'):5.0%}    {f('n2'):5.0%}     {f('n3'):5.0%}")
