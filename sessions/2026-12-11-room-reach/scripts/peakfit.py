"""Per-node speaker/mic fit from the loudest 'RB level peak' each near listener logged while a caller played
(logged whether or not the call was detected, so silent pairs count too).
dB(peak max) = speaker[caller, pitch] + mic[listener, pitch] + g[pitch, steps]. Usage: peakfit.py OUT_DIR"""
import math, re, sys, statistics as st
from collections import defaultdict
sys.path.insert(0, __file__.rsplit("\\", 1)[0].rsplit("/", 1)[0])
from nightreport import POS, steps, band

peaks = defaultdict(list)
for ln in set(open(sys.argv[1] + "/reasons.log", encoding="utf-8").read().splitlines()):
    m = re.match(r"^(\S+ \S+) (\d+) (R\d+) (R\d+) RB level peak=(\d+)", ln)
    if m:
        peaks[(int(m.group(2)), m.group(3), m.group(4))].append(int(m.group(5)))
# 90th percentile of the per-second peaks: the call's loud part, robust to one stray bang
cells = {k: 20 * math.log10(max(1, sorted(v)[int(len(v) * 0.9)])) for k, v in peaks.items() if len(v) >= 10}
nodes = sorted(POS, key=lambda x: int(x[1:]))
for p in sorted({k[0] for k in cells}):
    cp = {k: y for k, y in cells.items() if k[0] == p}
    grp = {k: band(steps(k[1], k[2])) for k in cp}
    spk, mic, g = defaultdict(float), defaultdict(float), defaultdict(float)
    for _ in range(300):
        for tgt, kf, rest in ((g, lambda k: grp[k], lambda k: spk[k[1]] + mic[k[2]]),
                              (spk, lambda k: k[1], lambda k: g[grp[k]] + mic[k[2]]),
                              (mic, lambda k: k[2], lambda k: g[grp[k]] + spk[k[1]])):
            acc = defaultdict(list)
            for k, y in cp.items():
                acc[kf(k)].append(y - rest(k))
            for kk, v in acc.items():
                tgt[kk] = sum(v) / len(v)
        for d in (spk, mic):
            mu = sum(d.values()) / len(d)
            for kk in d:
                d[kk] -= mu
    res = [y - g[grp[k]] - spk[k[1]] - mic[k[2]] for k, y in cp.items()]
    print("%5d Hz  spread left %.1f dB, %d cells, 1-step level %.0f, 2-step %.0f" % (
        p, st.pstdev(res), len(cp), 10 ** (g["1"] / 20), 10 ** (g.get("2", 0) / 20)))
    print("   speaker " + " ".join("%s%+3.0f" % (n, spk[n]) if n in spk else "%s  -" % n for n in nodes))
    print("   mic     " + " ".join("%s%+3.0f" % (n, mic[n]) if n in mic else "%s  -" % n for n in nodes))
