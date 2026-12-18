"""Research, 2026-12-18: rank callers after taking out each caller's loudness. Model per pitch, in dB:
level(c -> l) = caller_c + listener_l + path(c, l); caller and listener terms fitted by alternating means (the
listener term does not change a listener's ranking, the caller term does). Rank by the residual path term; reports
the neighbours among each listener's k loudest, raw vs corrected. Needs no layout: only the levels all nodes heard.
Usage: rankfit.py RUN_DIR..."""
import re, sys, math
from collections import defaultdict
sys.path.insert(0, __file__.replace("\\", "/").rsplit("/", 1)[0])
from nightreport import steps

for d in sys.argv[1:]:
    pk = defaultdict(list)
    for line in open(d + "/reasons.log", encoding="utf-8"):
        m = re.match(r"\S+ \S+ (\d+) (R\d+) (R\d+) RB level peak=(\d+)", line)
        if m and int(m.group(4)) > 300:
            pk[(m.group(2), m.group(3))].append(int(m.group(4)))
    L = {k: 20 * math.log10(sorted(sorted(v, reverse=True)[:16])[len(sorted(v, reverse=True)[:16]) // 2]) for k, v in pk.items()}
    cs = sorted({c for c, _ in L}); ls = sorted({l for _, l in L})
    cg = {c: 0.0 for c in cs}; lg = {l: 0.0 for l in ls}
    for _ in range(50):
        for l in ls:
            v = [L[(c, l)] - cg[c] for c in cs if (c, l) in L]; lg[l] = sum(v) / len(v)
        for c in cs:
            v = [L[(c, l)] - lg[l] for l in ls if (c, l) in L]; cg[c] = sum(v) / len(v)
        m0 = sum(cg.values()) / len(cg)
        cg = {c: g - m0 for c, g in cg.items()}
    res = {}
    for name, val in (("raw", lambda c, l: L[(c, l)]), ("caller-corrected", lambda c, l: L[(c, l)] - cg[c])):
        hit = tot = 0
        for l in ls:
            callers = sorted((c for c in cs if (c, l) in L), key=lambda c: -val(c, l))
            nb = [c for c in callers if steps(c, l) == 1]
            hit += sum(c in nb for c in callers[:len(nb)]); tot += len(nb)
        res[name] = (hit, tot)
    print(f"{d:28s} raw {res['raw'][0]}/{res['raw'][1]}  corrected {res['caller-corrected'][0]}/{res['caller-corrected'][1]}"
          f"   caller dB: " + " ".join(f"{c}{cg[c]:+.1f}" for c in cs))
