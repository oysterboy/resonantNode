"""Firefly sync from a field timeline's events.csv: when the field locks, how long it holds unison, where it drifts
and resyncs, and how long it falls silent.

  python tools/bench/fireflysync.py <dir> [<dir> ...] [--period 2000] [--tight 256] [--window 10] [--hz 2750]
                                    [--out sync.txt]

<dir> holds events.csv from `fieldtimeline.py record` (t = PC seconds, one clock for all nodes). Every played call
(kinds B and I, and A) is taken as a beat of a node's clock. Images before 2026-12-26 logged clock beats as kind A, so
in a run of theirs A means "beat" here, and fieldtimeline's own report, which reads them as answers, does not apply; a
firefly field answers nobody, so a newer run has no A. An operator's call (C) is not a beat. The node clocks are put on the PC's clock by fieldtimeline within a few tens of ms (its docstring), so spreads
below ~50 ms are not resolved.

What it computes:
- beats: calls grouped greedily; a beat opens at a call and takes the following calls within half a period, one per
  node. Per beat: nodes, spread (last minus first call, ms) and awake: the nodes with any call from half a period
  before the beat to one period after it. A node beats `awake_periods` times and then stays dark, so the awake set
  changes all the time; unison is judged against it, not against the whole run.
- lock: the first beat with every node of the run in it and spread <= --tight, as seconds after the first call.
- unison stretches: consecutive beats with every awake node in them (at least 3) and spread <= tight; and the looser
  "most" stretches (>= 3/4 of the awake nodes, spread <= tight).
- order r per window: for each period-long slice, r = |mean of exp(2 pi i t / period)| over its calls (1 = all at
  one instant, ~0 = spread over the period), averaged per --window seconds. Robust to the greedy grouping.
- silences: gaps between consecutive calls of the whole field; every gap >= 2 periods listed, the longest given.
The period is --period, or the median gap between a node's own consecutive calls when not given.
"""
import argparse
import cmath
import csv
import math
import os
import statistics
import sys


def load_calls(d, hz=None):
    rows = list(csv.DictReader(open(os.path.join(d, "events.csv"), encoding="utf-8")))
    calls = [(float(r["t"]), r["node"]) for r in rows
             if r["kind"] in ("A", "B", "I") and (hz is None or abs(int(r["hz"]) - hz) <= 125)]
    calls.sort()
    return calls


def own_period(calls):
    last, gaps = {}, []
    for t, n in calls:
        if n in last:
            gaps.append(t - last[n])
        last[n] = t
    return statistics.median(gaps) if gaps else None


def beats(calls, period):
    import bisect

    times = [t for t, _ in calls]
    out, cur, seen = [], [], set()
    for t, n in calls:
        if cur and (t - cur[0][0] > period / 2 or n in seen):
            out.append(cur)
            cur, seen = [], set()
        cur.append((t, n))
        seen.add(n)
    if cur:
        out.append(cur)
    res = []
    for b in out:
        lo = bisect.bisect_left(times, b[0][0] - period / 2)
        hi = bisect.bisect_left(times, b[0][0] + period)
        awake = len({n for _, n in calls[lo:hi]})
        res.append({"t": b[0][0], "nodes": len(b), "awake": awake, "spread_ms": (b[-1][0] - b[0][0]) * 1000.0})
    return res


def stretches(bs, ok):
    """Runs of consecutive beats that satisfy ok(beat): (start t, end t, beats)."""
    out, start, count = [], None, 0
    for i, b in enumerate(bs):
        if ok(b):
            if start is None:
                start, count = b["t"], 0
            count += 1
            end = b["t"]
        elif start is not None:
            out.append((start, end, count))
            start = None
    if start is not None:
        out.append((start, end, count))
    return out


def order_r(calls, period, t0, t1, window):
    """Mean r per window, from period-long slices stepped by half a period."""
    out = []
    w = t0
    while w < t1:
        rs = []
        s = w
        while s < min(w + window, t1):
            ph = [cmath.exp(2j * math.pi * t / period) for t, _ in calls if s <= t < s + period]
            if len(ph) >= 2:
                rs.append(abs(sum(ph) / len(ph)))
            s += period / 2
        out.append((w, statistics.mean(rs) if rs else None))
        w += window
    return out


def analyse(d, period=None, tight=256.0, window=10.0, hz=None):
    calls = load_calls(d, hz)
    lines = ["== %s%s" % (d, " (calls at %d Hz +- 125)" % hz if hz else "")]
    if len(calls) < 2:
        lines.append("fewer than two calls")
        return lines, {}
    nodes = sorted({n for _, n in calls}, key=lambda n: (len(n), n))
    if period is None:
        period = own_period(calls)
        src = "median own gap"
    else:
        period /= 1000.0
        src = "given"
    t0, t1 = calls[0][0], calls[-1][0]
    nn = len(nodes)
    bs = beats(calls, period)
    full = lambda b: b["nodes"] >= max(3, b["awake"]) and b["spread_ms"] <= tight
    mostly = lambda b: b["nodes"] >= max(3, math.ceil(0.75 * b["awake"])) and b["spread_ms"] <= tight
    lock = next((b for b in bs if b["nodes"] == nn and b["spread_ms"] <= tight), None)
    uni = stretches(bs, full)
    loose = stretches(bs, mostly)
    gaps = [(calls[i][0], calls[i + 1][0] - calls[i][0]) for i in range(len(calls) - 1)]
    long_gaps = [(t, g) for t, g in gaps if g >= 2 * period]
    longest = max(gaps, key=lambda x: x[1])
    s = {
        "nodes": nn,
        "calls": len(calls),
        "minutes": (t1 - t0) / 60.0,
        "period_s": period,
        "beats": len(bs),
        "lock_s": (lock["t"] - t0) if lock else None,
        "unison_longest_s": max((e - st + period for st, e, _ in uni), default=0.0),
        "unison_total_s": sum(e - st + period for st, e, _ in uni),
        "most_longest_s": max((e - st + period for st, e, _ in loose), default=0.0),
        "full_tight_pct": 100.0 * sum(1 for b in bs if full(b)) / len(bs),
        "silence_longest_s": longest[1],
        "silences_2p": len(long_gaps),
    }
    lines.append("%d nodes (%s), %d calls over %.1f min, period %.0f ms (%s), %d beats, tight = %.0f ms" % (
        nn, " ".join(nodes), len(calls), s["minutes"], period * 1000, src, len(bs), tight))
    lines.append("lock (all %d within %.0f ms): %s" % (nn, tight, "%.1f s after the first call" % s["lock_s"]
                                                         if lock else "never"))
    lines.append("beats with every awake node within tight: %.0f %%; unison stretches %d, longest %.1f s, total %.1f s" % (
        s["full_tight_pct"], len(uni), s["unison_longest_s"], s["unison_total_s"]))
    for st, e, c in uni[:12]:
        lines.append("  unison  %6.1f-%6.1f s  %3d beats" % (st - t0, e - t0 + period, c))
    if len(uni) > 12:
        lines.append("  ... %d more" % (len(uni) - 12))
    lines.append(">= 3/4 of the awake within %.0f ms: stretches %d, longest %.1f s" % (tight, len(loose),
                                                                                    s["most_longest_s"]))
    for st, e, c in [x for x in loose if x[2] >= 3][:12]:
        lines.append("  most    %6.1f-%6.1f s  %3d beats" % (st - t0, e - t0 + period, c))
    lines.append("silences >= 2 periods: %d; longest %.1f s at %.1f s" % (len(long_gaps), longest[1],
                                                                       longest[0] - t0))
    for t, g in long_gaps[:12]:
        lines.append("  silent  %6.1f s for %.1f s" % (t - t0, g))
    lines.append("per %.0f s: start, beats, median nodes per beat / awake, median spread ms, order r (bar)" % window)
    rs = dict(order_r(calls, period, t0, t1, window))
    w = t0
    while w < t1:
        wb = [b for b in bs if w <= b["t"] < w + window]
        r = rs.get(w)
        if wb:
            lines.append("  %6.0f s  %3d  %4.1f / %4.1f  %5.0f  %s  %s" % (
                w - t0, len(wb), statistics.median(b["nodes"] for b in wb),
                statistics.median(b["awake"] for b in wb),
                statistics.median(b["spread_ms"] for b in wb), "%.2f" % r if r is not None else "  - ",
                "#" * int(round((r or 0) * 20))))
        else:
            lines.append("  %6.0f s    0     -      -     -   (silent)" % (w - t0))
        w += window
    return lines, s


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    p.add_argument("dirs", nargs="+")
    p.add_argument("--period", type=float, help="clock period in ms (default: from the data)")
    p.add_argument("--tight", type=float, default=256.0, help="spread in ms that counts as one beat in unison")
    p.add_argument("--window", type=float, default=10.0, help="seconds per row of the time table")
    p.add_argument("--hz", type=int, help="only calls within 125 Hz of this pitch (one group of a two-pitch run)")
    p.add_argument("--out", help="also write the text here (one file for all dirs)")
    a = p.parse_args(argv)
    out, summary = [], []
    for d in a.dirs:
        lines, s = analyse(d, a.period, a.tight, a.window, a.hz)
        out += lines + [""]
        if s:
            summary.append((d, s))
    if len(summary) > 1:
        out.append("dir | nodes | min | period ms | lock s | unison longest / total s | >=3/4 longest s | "
                    "unison beats % | longest silence s | silences >= 2P")
        for d, s in summary:
            out.append("%s | %d | %.1f | %.0f | %s | %.1f / %.1f | %.1f | %.0f | %.1f | %d" % (
                os.path.basename(os.path.normpath(d)), s["nodes"], s["minutes"], s["period_s"] * 1000,
                "%.1f" % s["lock_s"] if s["lock_s"] is not None else "never", s["unison_longest_s"],
                s["unison_total_s"], s["most_longest_s"], s["full_tight_pct"], s["silence_longest_s"],
                s["silences_2p"]))
    text = "\n".join(out)
    print(text)
    if a.out:
        with open(a.out, "w", encoding="utf-8") as f:
            f.write(text + "\n")


if __name__ == "__main__":
    sys.exit(main())
