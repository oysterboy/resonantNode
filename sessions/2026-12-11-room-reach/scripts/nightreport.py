"""Morning report for the night listening test 2026-12-15/16 (nightreach.py output).
Steps = hops in the neighbour graph of layout.txt (a pair, or a middle node and its corners), so R2-R3 (1.9 m, same column) is 2 steps.
Usage: nightreport.py OUT_DIR [OUT_DIR ...]   (each with matrices.jsonl, optional reasons.log)
"""
import json
import math
import re
import statistics as st
import sys
from collections import defaultdict

POS = {"R2": (0, 0), "R1": (2, 0), "R5": (1, 1), "R3": (0, 2), "R4": (2, 2), "R8": (1, 3),
       "R7": (0, 4), "R6": (2, 4), "R11": (1, 5), "R9": (0, 6), "R10": (2, 6), "R12": (1, 7)}


# One step: the other node of the same pair, or a middle node and a corner of its square. Counted on the grid, not in
# metres: the next node in the same column is as far away as the other of the pair (1.9 m), but two steps.
NB = {a: [b for b in POS if (abs(POS[a][0] - POS[b][0]), abs(POS[a][1] - POS[b][1])) in ((2, 0), (1, 1))] for a in POS}


def steps(a, b):
    seen, front, d = {a}, [a], 0
    while front:
        if b in front:
            return d
        d += 1
        nxt = []
        for x in front:
            for y in NB[x]:
                if y not in seen:
                    seen.add(y)
                    nxt.append(y)
        front = nxt
    return 99


def band(s):
    return "1" if s == 1 else "2" if s == 2 else "3+"


def load_matrices(d):
    out = []
    for line in open(d + "/matrices.jsonl", encoding="utf-8"):
        out.append(json.loads(line))
    return out


def reach_table(mats, title):
    print("\n## %s: share of calls heard, by steps" % title)
    acc = defaultdict(lambda: [0, 0, 0, 0])  # heard, total, pairs, zero-pairs
    pair = defaultdict(lambda: [0, 0])
    for m in mats:
        for b, v in m["row"].items():
            if not v or b not in POS:
                continue
            h = min(v[0], m["n"])  # counter deltas above n mean extra detections (room noise), not more calls
            k = (m["pitch"], band(steps(m["caller"], b)))
            acc[k][0] += h
            acc[k][1] += m["n"]
            pair[(m["pitch"], m["caller"], b)][0] += h
            pair[(m["pitch"], m["caller"], b)][1] += m["n"]
    for (p, c, b), (h, t) in pair.items():
        k = (p, band(steps(c, b)))
        acc[k][2] += 1
        acc[k][3] += h == 0
    pitches = sorted({k[0] for k in acc})
    print("pitch   1 step            2 steps           3+ steps")
    for p in pitches:
        cells = []
        for bd in ("1", "2", "3+"):
            h, t, n, z = acc[(p, bd)]
            cells.append("%3.0f%% (0 in %2d/%2d)" % (100.0 * h / t, z, n) if t else "      -          ")
        print("%5d   %s" % (p, "  ".join(cells)))
    return pair


def one_step_detail(pair, pitches):
    print("\n## 1-step pairs, both directions (heard/called), per pitch")
    done = set()
    for p in pitches:
        rows = []
        for a in POS:
            for b in NB[a]:
                if (p, b, a) in done or (p, a, b) not in pair or (p, b, a) not in pair:
                    continue
                done.add((p, a, b))
                h1, t1 = pair[(p, a, b)]
                h2, t2 = pair[(p, b, a)]
                rows.append("%s>%s %2.0f%% %s>%s %2.0f%%" % (a, b, 100.0 * h1 / t1, b, a, 100.0 * h2 / t2))
        print("%5d  %s" % (p, " | ".join(rows)))


def stability(mats, title):
    print("\n## %s: 1-step hit rate per pass (drift over the night)" % title)
    acc = defaultdict(lambda: [0, 0])
    for m in mats:
        for b, v in m["row"].items():
            if v and b in POS and steps(m["caller"], b) == 1:
                acc[(m["pitch"], m["pass"])][0] += min(v[0], m["n"])
                acc[(m["pitch"], m["pass"])][1] += m["n"]
    for p in sorted({k[0] for k in acc}):
        ps = sorted(k[1] for k in acc if k[0] == p)
        print("%5d  %s" % (p, " ".join("%3.0f" % (100.0 * acc[(p, x)][0] / acc[(p, x)][1]) for x in ps)))


LINE = re.compile(r"^(\S+ \S+) (\d+) (R\d+) (R\d+) RB (.*)$")


def reasons(d, title):
    try:
        lines = set(open(d + "/reasons.log", encoding="utf-8").read().splitlines())
    except OSError:
        return {}
    out = defaultdict(lambda: defaultdict(int))  # (pitch, band) -> outcome -> count
    amp = defaultdict(list)  # (pitch, caller, listener) -> amp values
    calls = defaultdict(int)
    for ln in lines:
        m = LINE.match(ln)
        if not m:
            continue
        _, p, c, b, rest = m.groups()
        p = int(p)
        if c not in POS or b not in POS:
            continue
        k = (p, band(steps(c, b)))
        if rest.startswith("verdict"):
            if "valid=1" in rest:
                out[k]["valid"] += 1
            else:
                f = re.search(r"failed=(\S+)", rest)
                out[k]["fail " + (f.group(1) if f else "?")] += 1
        elif rest.startswith("reject reason="):
            out[k][rest.split()[1].split("=")[1]] += 1
        elif rest.startswith("inspect"):
            a = re.search(r"amp=\S+?:(\d+)", rest)
            if a:
                amp[(p, c, b)].append(int(a.group(1)))
    print("\n## %s: what the detector logged, per pitch and steps" % title)
    print("(verdicts are whole calls; reject lines are fragments, several per call)")
    for k in sorted(out):
        o = out[k]
        items = sorted(o.items(), key=lambda x: -x[1])
        print("%5d %-2s  %s" % (k[0], k[1], "  ".join("%s %d" % it for it in items)))
    print("\n## %s: carrier amp (limit 1500), median per pitch and steps" % title)
    byk = defaultdict(list)
    for (p, c, b), v in amp.items():
        byk[(p, band(steps(c, b)))].append(st.median(v))
    for k in sorted(byk):
        v = sorted(byk[k])
        below = sum(x < 1500 for x in v)
        print("%5d %-2s  pairs %2d  median %5.0f  range %5.0f-%5.0f  pairs below 1500: %d" % (
            k[0], k[1], len(v), st.median(v), v[0], v[-1], below))
    return amp


def node_factors(amp, title):
    """dB(amp) = speaker[caller] + mic[listener] + g[pitch, steps], fitted by alternating means; factors centred on 0."""
    cells = {(p, c, b): 20 * math.log10(st.median(v)) for (p, c, b), v in amp.items() if len(v) >= 2}
    if len(cells) < 20:
        return
    grp = {k: (k[0], band(steps(k[1], k[2]))) for k in cells}
    spk, mic, g = defaultdict(float), defaultdict(float), defaultdict(float)
    for _ in range(300):
        for tgt, keyf, rest in ((g, lambda k: grp[k], lambda k: spk[k[1]] + mic[k[2]]),
                                (spk, lambda k: k[1], lambda k: g[grp[k]] + mic[k[2]]),
                                (mic, lambda k: k[2], lambda k: g[grp[k]] + spk[k[1]])):
            acc = defaultdict(list)
            for k, y in cells.items():
                acc[keyf(k)].append(y - rest(k))
            for kk, v in acc.items():
                tgt[kk] = sum(v) / len(v)
        for d in (spk, mic):
            mu = sum(d.values()) / len(d)
            for kk in d:
                d[kk] -= mu
    res = [y - g[grp[k]] - spk[k[1]] - mic[k[2]] for k, y in cells.items()]
    print("\n## %s: per-node level fit from carrier amp (dB vs the average node)" % title)
    print("residual spread %.1f dB over %d pair-pitch cells (only calls that reached inspection)" % (st.pstdev(res), len(cells)))
    print("node  as caller (speaker)  as listener (mic)")
    for n in sorted(POS, key=lambda x: int(x[1:])):
        cs = sum(1 for k in cells if k[1] == n)
        ls = sum(1 for k in cells if k[2] == n)
        print("%-4s  %s (%3d cells)      %s (%3d cells)" % (
            n, "%+5.1f" % spk[n] if cs else "   - ", cs, "%+5.1f" % mic[n] if ls else "   - ", ls))


if __name__ == "__main__":
    for d in sys.argv[1:]:
        mats = load_matrices(d)
        pair = reach_table(mats, d)
        one_step_detail(pair, sorted({m["pitch"] for m in mats}))
        stability(mats, d)
        amp = reasons(d, d)
        if amp:
            node_factors(amp, d)
