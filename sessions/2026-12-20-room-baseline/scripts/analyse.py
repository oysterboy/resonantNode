"""The room baseline's table from traces.jsonl (baseline.py): per signal, pitch, emitter and listener the level above
the listener's floor and the distance, the floor per pitch per node, and a decay per emitter from the impulses.

Trace values are 2 x dB re one LSB of the 24-bit sample, per 8 ms window (docs/notes_manual.md, "Room capture by
radio"). Floor: the median tone level of the listener's silence holds at that pitch. The `wide` pitches have no silence
hold; their floor is the median of the same trace before the call arrives (own_floor), which on the beeps agrees with
the silence holds (median difference 0 to -0.5 dB per pass). Until 2026-12-25 it was the trace's single quietest
window, which put every `wide` level about 25 dB too high. Level: the highest window of the
held 2.6 s, minus the floor. Decay: from the impulse's peak window at the listener, the time until the tone level is
20 dB lower (or back at floor + 3 dB), times 3 as a T60 estimate; the median over listeners and repeats.

usage: analyse.py <dir> [--layout layout.txt]   writes <dir>/table.md
"""
import json, math, os, statistics as st, sys
from collections import defaultdict

d = sys.argv[1]
# Grid of the 2026-12-11 layout (bench sessions/2026-12-11-room-reach/layout.txt), neighbours about 1.9 m apart.
POS = {"R2": (0, 0), "R1": (2, 0), "R5": (1, 1), "R3": (0, 2), "R4": (2, 2), "R8": (1, 3), "R7": (0, 4), "R6": (2, 4),
       "R11": (1, 5), "R9": (0, 6), "R10": (2, 6), "R12": (1, 7)}
STEP_M = 0.95  # one grid unit; a row pair is 2 units = 1.9 m
rows = [json.loads(l) for l in open(os.path.join(d, "traces.jsonl"), encoding="utf-8") if l.strip()]
db = lambda v: v / 2.0
floor = defaultdict(list)
for r in rows:
    if r["signal"] == "silence" and r["tone"]:
        floor[(r["node"], r["pitch"])].append(st.median(r["tone"]))
fl = {k: db(st.median(v)) for k, v in floor.items()}
fbb = defaultdict(list)
for r in rows:
    if r["signal"] == "silence" and r["bb"]:
        fbb[r["node"]].append(st.median(r["bb"]))


def own_floor(tone):
    """A trace's floor in dB without a silence hold: the median of the windows before the sound rises to within 20 dB
    of its peak; of the whole trace when nothing stands 20 dB out or too little lies before the rise."""
    whole, peak = st.median(tone), max(tone)
    rise = next(i for i, v in enumerate(tone) if v >= peak - 40)
    return db(st.median(tone[:rise - 3]) if peak - whole >= 40 and rise >= 33 else whole)


level = defaultdict(list)
decay = defaultdict(list)
for r in rows:
    if r["signal"] == "silence" or not r["tone"]:
        continue
    f = fl.get((r["node"], r["pitch"]))
    if f is None:
        f = own_floor(r["tone"])
    peak_i = max(range(len(r["tone"])), key=lambda i: r["tone"][i])
    peak = db(r["tone"][peak_i])
    level[(r["signal"], r["pitch"], r["emitter"], r["node"])].append(peak - f)
    if r["signal"] in ("impulse", "click") and peak - f > 10:
        for j in range(peak_i, len(r["tone"])):
            if db(r["tone"][j]) <= max(peak - 20, f + 3):
                decay[r["emitter"]].append((j - peak_i) * r["win_ms"] * 3 / 1000.0)
                break
dist = lambda a, b: math.dist(POS[a], POS[b]) * STEP_M if a in POS and b in POS else float("nan")
with open(os.path.join(d, "table.md"), "w", encoding="utf-8", newline="\n") as out:
    out.write("# Room baseline table (%s)\n\nFrom `traces.jsonl` by `scripts/analyse.py`. dB above the listener's floor at the pitch (`wide`: the same trace before the call); distance from the layout grid.\n\n" % os.path.basename(os.path.abspath(d)))
    out.write("## Floor per node (dB re 1 LSB, median of the silence holds)\n\n| Node | broadband | " + " | ".join(str(p) for p in sorted({k[1] for k in fl})) + " |\n|---|---|" + "---|" * len({k[1] for k in fl}) + "\n")
    for n in sorted({k[0] for k in fl}, key=lambda x: int(x[1:])):
        out.write("| %s | %.1f | %s |\n" % (n, db(st.median(fbb[n])) if fbb[n] else float("nan"),
                                         " | ".join("%.1f" % fl.get((n, p), float("nan")) for p in sorted({k[1] for k in fl}))))
    out.write("\n## Decay per emitter (T60 estimate from T20, s; median over listeners and repeats)\n\n| Emitter | T60 s | n |\n|---|---|---|\n")
    for e, v in sorted(decay.items()):
        out.write("| %s | %.2f | %d |\n" % (e, st.median(v), len(v)))
    out.write("\n## Level per signal, pitch, emitter -> listener (dB above floor, median of repeats)\n\n| Signal | Hz | Emitter | Listener | m | dB | n |\n|---|---|---|---|---|---|---|\n")
    for (sig, hz, e, n), v in sorted(level.items(), key=lambda x: (x[0][0], x[0][1], x[0][2], dist(x[0][2], x[0][3]))):
        out.write("| %s | %d | %s | %s | %.1f | %.1f | %d |\n" % (sig, hz, e, n, dist(e, n), st.median(v), len(v)))
print("written", os.path.join(d, "table.md"))
