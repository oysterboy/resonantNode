"""Which feature of a received call separates 1-step neighbours from nodes further away (room capture traces)?
Per listener trace: rise (peak over the quiet tenth), onset (dB gained in the first 24 ms after crossing floor+6 dB),
mod (median |change| between 8 ms windows while within 10 dB of the peak: trill dips that the reverb has not filled),
early (dB of the first 48 ms after onset relative to the peak), tonal (tone minus broadband at the peak).
For each feature: the threshold that keeps every 1-step pair, and what share of 2- and 3+-step pairs it lets through.
Usage: roomsep.py room_2026-12-17c/traces.jsonl"""
import json, sys, statistics as st
from collections import defaultdict
sys.path.insert(0, __file__.replace("\\", "/").rsplit("/", 1)[0])
from nightreport import steps

def feats(t, b):
    s = sorted(t); fl = s[len(s) // 10]; pk = max(t)
    if pk - fl < 12: return None
    i0 = next(i for i, x in enumerate(t) if x > fl + 12)
    on = [i for i, x in enumerate(t) if x >= pk - 20]
    seg = t[on[0]:on[-1] + 1]
    mod = st.median(abs(seg[i + 1] - seg[i]) for i in range(len(seg) - 1)) / 2
    ip = t.index(pk)
    return {"rise": (pk - fl) / 2, "onset": (max(t[i0:i0 + 4]) - t[i0]) / 2 + 3,
            "mod": mod, "early": (max(t[i0:i0 + 6]) - pk) / 2, "tonal": (t[ip] - b[ip]) / 2,
            "peak_ms": (ip - i0) * 8}

rows = defaultdict(list)
for line in open(sys.argv[1]):
    r = json.loads(line)
    if r["node"] == r["caller"]: continue
    f = feats(r["tone"], r["bb"])
    if f: rows[r["pitch"]].append((steps(r["caller"], r["node"]), r["caller"], r["node"], f))

for p in sorted(rows):
    print("pitch", p)
    for k in ("rise", "onset", "mod", "early", "tonal", "peak_ms"):
        by = defaultdict(list)
        for s, c, n, f in rows[p]: by[min(s, 3)].append(f[k])
        sign = 1 if st.median(by[1]) >= st.median(by[3]) else -1   # which side the neighbours sit on
        thr = min(sign * v for v in by[1])
        let = {s: sum(1 for v in by[s] if sign * v >= thr) / len(by[s]) for s in (2, 3)}
        print(f"  {k:7s} 1st {st.median(by[1]):6.1f}  2st {st.median(by[2]):6.1f}  3+ {st.median(by[3]):6.1f}"
              f"   keep all 1-step -> passes 2st {let[2]:4.0%}, 3+ {let[3]:4.0%}")
