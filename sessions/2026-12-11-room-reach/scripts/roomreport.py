"""Room capture report (roomcap.py traces.jsonl): per pitch and step distance (0 = the caller's own mic), from the
level at the pitch in 8 ms windows: how far the call rises over the floor, how long it stays within 10 dB of its
peak, how many dips of 10 dB or more break it, and how fast the tail falls (dB per 100 ms, with the RT60 that rate
means). Medians over calls; usage: roomreport.py room_2026-12-17/traces.jsonl"""
import json
import statistics as st
import sys
from collections import defaultdict

sys.path.insert(0, __file__.replace("\\", "/").rsplit("/", 1)[0])
from nightreport import steps  # noqa: E402

W = 8  # ms per window


def metrics(v):
    """v: 2 x dB per window. -> dict or None (no call above the floor)."""
    if len(v) < 60:
        return None
    floor = sorted(v)[len(v) // 10]  # the quiet tenth: the call can start at the first window
    peak = max(v)
    if peak - floor < 12:  # under 6 dB: nothing arrived
        return {"rise_db": (peak - floor) / 2.0, "heard": False}
    ip = v.index(peak)
    on = [i for i, x in enumerate(v) if x >= peak - 20]  # within 10 dB of the peak
    first, last = on[0], on[-1]
    dips = 0
    inside = False
    for x in v[first:last + 1]:
        low = x < peak - 20
        if low and not inside:
            dips += 1
        inside = low
    # tail: from the last window within 10 dB of the peak down to floor + 6 dB
    end = last
    while end + 1 < len(v) and v[end + 1] > floor + 12:
        end += 1
    tail_ms = (end - last) * W
    fall_db = (v[last] - (floor + 12)) / 2.0
    rate = fall_db / (tail_ms / 100.0) if tail_ms > 0 else None  # dB per 100 ms
    return {"rise_db": (peak - floor) / 2.0, "heard": True, "on_ms": (last - first + 1) * W, "dips": dips,
            "tail_ms": tail_ms, "rate": rate, "floor_db": floor / 2.0}


rows = defaultdict(list)
for line in open(sys.argv[1], encoding="utf-8"):
    r = json.loads(line)
    m = metrics(r["tone"])
    if m is None:
        continue
    s = 0 if r["node"] == r["caller"] else min(steps(r["caller"], r["node"]), 3)
    rows[(r["pitch"], s)].append(m)


def med(xs):
    xs = [x for x in xs if x is not None]
    return st.median(xs) if xs else float("nan")


print("pitch steps  n  heard  rise_dB  within10dB_ms  dips  tail_ms  fall_dB/100ms  RT60_s")
for (p, s) in sorted(rows):
    ms = rows[(p, s)]
    h = [m for m in ms if m["heard"]]
    rate = med([m["rate"] for m in h])
    print("%5d  %-5s %3d  %3d%%  %6.1f  %8.0f  %8.1f  %6.0f  %8.1f  %6.2f" % (
        p, "own" if s == 0 else ("3+" if s == 3 else s), len(ms), 100 * len(h) / len(ms), med([m["rise_db"] for m in ms]),
        med([m["on_ms"] for m in h]), med([m["dips"] for m in h]), med([m["tail_ms"] for m in h]), rate,
        6.0 / rate if rate == rate and rate > 0 else float("nan")))
