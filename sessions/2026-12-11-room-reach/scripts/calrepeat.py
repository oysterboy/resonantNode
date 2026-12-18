"""Repeatability of calibration runs: per pair (caller -> listener) the median of the loudest 16 per-second call peaks,
compared between two runs at the same pitch, in dB. Usage: calrepeat.py RUN_A RUN_B"""
import re, sys, math, statistics as st
from collections import defaultdict
sys.path.insert(0, __file__.replace("\\", "/").rsplit("/", 1)[0])
from nightreport import steps
def load(d):
    pk = defaultdict(list)
    for line in open(d + "/reasons.log", encoding="utf-8"):
        m = re.match(r"\S+ \S+ (\d+) (R\d+) (R\d+) RB level peak=(\d+)", line)
        if m and int(m.group(4)) > 300:
            pk[(m.group(2), m.group(3))].append(int(m.group(4)))
    return {k: (st.median(sorted(v, reverse=True)[:16]), sorted(v, reverse=True)[:16]) for k, v in pk.items() if len(v) >= 4}
a, b = load(sys.argv[1]), load(sys.argv[2])
common = sorted(set(a) & set(b))
db = {k: 20 * math.log10(b[k][0] / a[k][0]) for k in common}
v = sorted(db.values())
print(f"{len(common)} pairs; median change {st.median(v):+.1f} dB; middle half {v[len(v)//4]:+.1f}..{v[3*len(v)//4]:+.1f} dB; "
      f"within 1 dB {sum(abs(x)<=1 for x in v)/len(v):.0%}, within 2 dB {sum(abs(x)<=2 for x in v)/len(v):.0%}")
near = [db[k] for k in common if steps(*k) == 1]
print(f"neighbour pairs: {len(near)}, within 1 dB {sum(abs(x)<=1 for x in near)/len(near):.0%}, within 2 dB {sum(abs(x)<=2 for x in near)/len(near):.0%}")
# spread inside one run: p10 vs median per pair (how uneven the calls of one pair are)
sp = [20*math.log10(st.median(x[1])/sorted(x[1])[max(0,int(len(x[1])*0.1))]) for x in a.values()]
print(f"inside run A: p10 sits {st.median(sp):.1f} dB under the pair median (median over pairs), worst {max(sp):.1f} dB")
print("largest changes (neighbour pairs marked *):")
for k in sorted(common, key=lambda k: -abs(db[k]))[:8]:
    print(f"  {k[0]:>3}->{k[1]:<3} {'*' if steps(*k)==1 else ' '} {db[k]:+5.1f} dB  median {a[k][0]:.0f} -> {b[k][0]:.0f}  p10 {sorted(a[k][1])[1]} -> {sorted(b[k][1])[1]}")
