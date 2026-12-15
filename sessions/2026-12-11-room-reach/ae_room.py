"""An original percussion-and-blips sketch in the manner of Autechre for the 12 nodes: every node loops its own
Euclidean pattern over its own cycle length (polymetric, so the patterns drift against each other), synth notes are
short blips from small off-key sets. Grid 32nds, GO bpm=240 (a 120 feel), 40 bars of 32 = 1280 ticks, 80 s.
Sections of 8 bars: sparse, build, ratchet (32nd bursts), strip, all. Prints the LOAD lines; no port touched.
"""
import random
import sys

sys.path.insert(0, "tools/jingle")
import jingle  # noqa: E402
import score  # noqa: E402

FAST = "--double" in sys.argv  # double time: every step and bar half as long (the grid is 64ths then)
BAR, BARS = (16 if FAST else 32), 40
TOTAL = BAR * BARS
K, S, H, O, C, T = (score.DRUMS[x] for x in "kshoct")
rng = random.Random(4417)


def euclid(k, n, rot=0):
    """k onsets spread over n steps (Bjorklund by the bresenham form), rotated."""
    return [((i + rot) * k) % n < k for i in range(n)]


def section(t):
    return ("sparse", "build", "ratchet", "strip", "all")[min(t // (8 * BAR), 4)]


# node: (kind, codes or pitches, onsets, cycle in steps, step in ticks, density by section)
VOICES = {
    "R7": ("drum", [K], 5, 22, 2, {"sparse": 1.0, "build": 1.0, "ratchet": 0.8, "strip": 1.0, "all": 1.0}),
    "R6": ("drum", [K, T], 3, 13, 2, {"sparse": 0.0, "build": 0.7, "ratchet": 0.9, "strip": 0.0, "all": 1.0}),
    "R10": ("drum", [S], 4, 15, 2, {"sparse": 0.5, "build": 0.9, "ratchet": 1.0, "strip": 0.6, "all": 1.0}),
    "R11": ("drum", [S, O], 3, 11, 2, {"sparse": 0.0, "build": 0.6, "ratchet": 0.9, "strip": 0.4, "all": 1.0}),
    "R8": ("drum", [H], 7, 16, 2, {"sparse": 0.6, "build": 0.8, "ratchet": 0.9, "strip": 0.3, "all": 0.9}),
    "R9": ("drum", [O, H, C], 2, 19, 2, {"sparse": 0.0, "build": 0.4, "ratchet": 0.6, "strip": 0.0, "all": 0.7}),
    "R12": ("drum", [T, T, K], 5, 17, 2, {"sparse": 0.3, "build": 0.7, "ratchet": 0.8, "strip": 0.5, "all": 1.0}),
    "R2": ("note", [86, 91, 89, 94, 83], 3, 7, 4, {"sparse": 0.6, "build": 0.7, "ratchet": 0.5, "strip": 0.8, "all": 0.8}),
    "R1": ("note", [79, 85, 82, 88], 4, 9, 4, {"sparse": 0.0, "build": 0.6, "ratchet": 0.5, "strip": 0.7, "all": 0.8}),
    "R5": ("note", [66, 72, 61, 75], 3, 11, 4, {"sparse": 0.5, "build": 0.6, "ratchet": 0.0, "strip": 0.6, "all": 0.7}),
    "R3": ("note", [63, 70, 68], 2, 9, 4, {"sparse": 0.0, "build": 0.5, "ratchet": 0.4, "strip": 0.5, "all": 0.7}),
    "R4": ("note", [50, 53, 49, 56], 3, 23, 2, {"sparse": 0.4, "build": 0.6, "ratchet": 0.7, "strip": 0.0, "all": 0.8}),
}
INST = {"R2": "bell", "R1": "pluck", "R5": "pluck", "R3": "bell", "R4": "bass"}

ev = {n: {} for n in VOICES}
for node, (kind, values, k, cycle, step, dens) in VOICES.items():
    n_steps, unit = cycle, (step // 2 if FAST else step)  # the cycle counts steps of `step` ticks
    pat = euclid(k, n_steps)
    vi = 0
    t = 0
    while t < TOTAL:
        sec = section(t)
        # the pattern rotates once per 4 bars: the same cycle, a new accent
        rot = (t // (4 * BAR)) % n_steps
        cyc_pos = (t // unit) % n_steps
        if pat[(cyc_pos + rot) % n_steps] and rng.random() < dens[sec]:
            v = values[vi % len(values)]
            vi += 1
            ev[node][t] = v
            if kind == "note":
                ev[node][t + 1] = 0  # a blip: one 32nd, then silence
            if sec == "ratchet" and kind == "drum" and rng.random() < 0.35:
                for r in (1, 2, 3):  # a 32nd burst
                    if t + r < TOTAL and (t + r) not in ev[node]:
                        ev[node][t + r] = v
        t += unit

# the last bar: silence, then one hit travelling front to back
ORDER = ["R2", "R1", "R5", "R3", "R4", "R8", "R7", "R6", "R11", "R9", "R10", "R12"]
end = (BARS - 1) * BAR
for i, node in enumerate(ORDER):
    for t in list(ev[node]):
        if t >= end:
            del ev[node][t]
    ev[node][end] = 0
    kind, values = VOICES[node][0], VOICES[node][1]
    gap = 1 if FAST else 2
    ev[node][end + gap * i] = values[0]
    if kind == "note":
        ev[node][end + gap * i + 1] = 0


def voice(node):
    times = sorted(t for t in ev[node] if t < TOTAL)
    seq = []
    if not times or times[0] > 0:
        seq.append((0, times[0] if times else TOTAL))
    for i, t in enumerate(times):
        end_t = times[i + 1] if i + 1 < len(times) else TOTAL
        v, d = ev[node][t], end_t - t
        while d > score.MAX_NOTE_TICKS:
            seq.append((v, score.MAX_NOTE_TICKS))
            v = 0
            d -= score.MAX_NOTE_TICKS
        seq.append((v, d))
    out = []
    for p, d in seq:
        if p == 0 and out and out[-1][0] == 0 and out[-1][1] + d <= score.MAX_NOTE_TICKS:
            out[-1] = (0, out[-1][1] + d)
        else:
            out.append((p, d))
    return out


for node in ORDER:
    inst = INST.get(node, "drums")
    seq = [(score.fold(p, inst) if p and not score.is_drum(p) else p, d) for p, d in voice(node)]
    text = score.render(seq, inst)
    n = len(score.parse(text))
    print("# %-4s %-6s %3d entries ticks=%d" % (node, inst, n, score.total_ticks(text)), file=sys.stderr)
    assert n <= score.MAX_NOTES, (node, n)
    assert score.total_ticks(text) == TOTAL, node
    for line in jingle.commands_for(node, text):
        print(line)
