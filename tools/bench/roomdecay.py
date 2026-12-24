"""Reverberation, reach and repeatability of a room baseline (traces.jsonl of the bench session
2026-12-20-room-baseline, scripts/baseline.py), read without the traps of that session's own analyse.py:

  - Decay: a 125 Hz wide tone level dips 10-20 dB for single 8 ms windows long before the sound has decayed, so "the
    first window 20 dB down" reads far too short (0.2 s where the curve says 1 s). Here: backward integration of each
    impulse at each listener (T20, -5 to -25 dB, the noise power taken off), and a line through the mean decay curve of
    all pairs (-10 to -35 dB). The emitter's own mic is left out: it hears mostly its own speaker.
  - Level: the received level itself, not the level above the floor, which moves with the traffic.

usage: roomdecay.py <pass dir> [<pass dir> ...]    (one table per pass, then the change between passes)
"""
import json, math, os, statistics as st, sys
from collections import defaultdict

import numpy as np

# Grid of the 2026-12 room (bench sessions/2026-12-11-room-reach/layout.txt); one unit is 0.95 m.
POS = {"R2": (0, 0), "R1": (2, 0), "R5": (1, 1), "R3": (0, 2), "R4": (2, 2), "R8": (1, 3), "R7": (0, 4), "R6": (2, 4),
       "R11": (1, 5), "R9": (0, 6), "R10": (2, 6), "R12": (1, 7)}
STEP_M = 0.95
MIN_RANGE_DB = 40


def dist(a, b):
    return math.dist(POS[a], POS[b]) * STEP_M


def slope_t60(curve, hi, lo, win_s):
    """T60 from a line through the part of a dB curve between hi and lo; None when it is too short to fit."""
    i = [k for k, v in enumerate(curve) if lo <= v <= hi]
    if len(i) < 4:
        return None
    s = np.polyfit(np.array(i) * win_s, np.asarray(curve)[i], 1)[0]
    return -60 / s if s < 0 else None


def decay(rows):
    t20, curves = [], []
    for r in rows:
        if r["signal"] != "impulse" or r["emitter"] == r["node"]:
            continue
        x = np.array(r["tone"]) / 2.0  # the trace holds 2 x dB
        y, win = x[int(x.argmax()):], r["win_ms"] / 1000.0
        noise = float(np.median(10 ** (x[-60:] / 10)))
        noise_db = 10 * math.log10(noise)
        if y[0] - noise_db < MIN_RANGE_DB:
            continue
        end = next((j for j in range(len(y)) if y[j] <= noise_db + 5), len(y))
        e = np.maximum(10 ** (y[:end] / 10) - noise, 1e-9)
        s = 10 * np.log10(np.cumsum(e[::-1])[::-1])
        t = slope_t60(s - s[0], -5, -25, win)
        if t:
            t20.append(t)
        if len(y) >= 125:
            curves.append(10 ** ((y[:125] - y[0]) / 10))
    mean = 10 * np.log10(np.mean(curves, 0))
    return t20, slope_t60(mean, -10, -35, 0.008), mean


def levels(rows):
    lv = defaultdict(list)
    for r in rows:
        if r["signal"] == "beep" and r["emitter"] != r["node"]:
            lv[(r["pitch"], r["emitter"], r["node"])].append(max(r["tone"]) / 2.0)
    return {k: st.median(v) for k, v in lv.items()}


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    passes = {}
    for d in sys.argv[1:]:
        rows = [json.loads(x) for x in open(os.path.join(d, "traces.jsonl"), encoding="utf-8") if x.strip()]
        t20, tmean, mean = decay(rows)
        lv = passes[d] = levels(rows)
        print("== %s" % d)
        print("T60: %.2f s median T20 of %d impulses (10-90 %%: %.2f-%.2f); %.2f s from the mean curve" % (
            st.median(t20), len(t20), np.percentile(t20, 10), np.percentile(t20, 90), tmean))
        print("mean curve, dB at 0 / 40 / 80 / 200 / 400 / 600 ms: " + " / ".join("%.0f" % mean[k] for k in (0, 5, 10, 25, 50, 75)))
        for name, a, b in (("up to 1.9 m", 0, 1.95), ("2-4 m", 1.95, 4), ("over 4 m", 4, 99)):
            v = [x for (_, e, n), x in lv.items() if a < dist(e, n) <= b]
            print("beep level %-11s median %.1f dB (10-90 %%: %.1f-%.1f)" % (name, st.median(v), np.percentile(v, 10), np.percentile(v, 90)))
        xs = np.array([math.log2(dist(e, n)) for (_, e, n) in lv])
        ys = np.array(list(lv.values()))
        fit = np.polyfit(xs, ys, 1)
        print("%.1f dB per doubling of distance; single pairs scatter +-%.1f dB (sd) around that" % (
            fit[0], np.std(ys - np.polyval(fit, xs))))
        fl = defaultdict(list)
        for r in rows:
            if r["signal"] == "silence":
                fl[r["pitch"]].append(st.median(r["tone"]) / 2.0)
        print("floor per pitch, dB: " + ", ".join("%d %.0f" % (p, st.median(v)) for p, v in sorted(fl.items())))
    names = list(passes)
    for a, b in zip(names, names[1:]):
        ch = [passes[b][k] - passes[a][k] for k in passes[a] if k in passes[b]]
        print("%s -> %s: level change per pair, median %.1f dB, median size %.1f dB" % (a, b, st.median(ch), st.median(map(abs, ch))))


if __name__ == "__main__":
    main()
