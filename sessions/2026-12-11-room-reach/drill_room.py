"""An original drill'n'bass sketch (in the manner of Squarepusher) for the 12 nodes. The grid is 32nds: GO at
bpm=300 plays it as 150 bpm. Am9 - Fmaj7#11 - Dm9 - E7#9, 2 bars each. 48 bars:
intro 0-7 (pads, sparse hats, lead from 4), A 8-23 (break, bass, pads, lead phrases), drill 24-27 (snare rolls
circling the room), B 28-39 (edited breaks, full lead), glitch 40-43 (hits scattered over all 12), outro 44-47.
Every voice is events on that grid; an event lasts until the node's next one. Prints the LOAD lines; no port touched.
"""
import random
import sys

sys.path.insert(0, "tools/jingle")
import jingle  # noqa: E402
import score  # noqa: E402

BAR, BARS = 32, 48
K, S, H, O, C, T = (score.DRUMS[x] for x in "kshoct")
ORDER = ["R2", "R1", "R5", "R3", "R4", "R8", "R7", "R6", "R11", "R9", "R10", "R12"]  # front to back
rng = random.Random(1508)

CHORDS = [  # pads (3 voices), lead tones, bass root (octave 3: above the speakers' floor)
    ((64, 67, 71), (69, 72, 76, 79, 83), 57),  # Am9
    ((64, 69, 71), (65, 69, 72, 76, 83), 53),  # Fmaj7#11
    ((65, 69, 76), (62, 65, 69, 72, 76), 50),  # Dm9
    ((68, 74, 79), (64, 68, 74, 79, 80), 52),  # E7#9
]
ev = {n: {} for n in ORDER}


def put(node, t, v):
    ev[node][t] = v


def chord(b):
    return CHORDS[(b // 2) % 4]


def section(b):
    for name, end in (("intro", 8), ("A", 24), ("drill", 28), ("B", 40), ("glitch", 44), ("outro", 48)):
        if b < end:
            return name


# pads: every 2 bars, all but the glitch bars (they go silent there and come back on the outro)
for b in range(0, BARS, 2):
    for i, node in enumerate(("R4", "R3", "R5")):
        put(node, b * BAR, 0 if section(b) == "glitch" else chord(b)[0][i])

# breaks: K, S, H positions per bar (32nds)
BREAKS = {
    "two": ((0, 20), (8, 24), range(0, 32, 4)),
    "amen": ((0, 4, 20, 22), (8, 14, 18, 24, 28, 30), range(0, 32, 4)),
    "drill": ((0, 6, 12, 20), (8, 24, 26, 27, 28, 29, 30, 31), range(0, 32, 4)),
    "stutter": ((0, 1, 2, 16), (8, 9, 10, 24, 26, 28, 30, 31), (4, 12, 20)),
    "displace": ((0, 10, 20, 26), (6, 16, 30), (2, 14, 18, 22)),
    "fold": ((0, 3, 6, 19, 22), (8, 12, 24, 25, 28), (4, 16, 20)),
}
snare_flip = 0
for b in range(BARS):
    s, t0 = section(b), b * BAR
    if s == "intro":
        if b >= 4:
            for t in range(0, 32, 8):
                put("R8", t0 + t, H)
        continue
    if s in ("drill", "glitch", "outro"):
        continue
    if s == "A":
        name = "drill" if b % 4 == 3 else ("amen" if b % 2 else "two")
    else:
        name = rng.choice(["amen", "stutter", "displace", "fold", "drill"])
    ks, ss, hs = BREAKS[name]
    for t in ks:
        put("R7", t0 + t, K)
    put("R6", t0, C if b in (8, 16, 28, 36) else K)
    for t in ss:
        put(("R10", "R11")[snare_flip % 2], t0 + t, S)
        snare_flip += 1
    for t in hs:
        put("R8", t0 + t, O if t == 28 and name == "two" else H)
    # silence each drum node where its last hit would otherwise ring into the next bar's start
for node in ("R7", "R10", "R11", "R8"):
    pass

# drill: a snare roll circling the room, 32nds, getting denser; pads hold
roll_nodes = ["R2", "R1", "R8", "R7", "R6", "R11", "R10", "R12", "R9"]
for b in range(24, 28):
    step = (4, 2, 2, 1)[b - 24]
    for i, t in enumerate(range(0, 32, step)):
        put(roll_nodes[(i + b) % len(roll_nodes)], b * BAR + t, S if b < 27 or t < 24 else T)
    put("R6", b * BAR, K)

# bass: alternating bars R9 / R12, a slap line with octave pops and a chromatic run
for b in range(BARS):
    s = section(b)
    if s not in ("A", "B"):
        continue
    r = chord(b)[2]
    node = ("R9", "R12")[b % 2]
    t0 = b * BAR
    line = [(0, r), (6, r + 12), (8, r), (12, r + 7), (14, r + 10), (16, r + 12)]
    if b % 2:
        line += [(19, r + 11), (20, r + 10), (21, r + 9), (22, r + 7), (24, r)]
    else:
        line += [(22, r + 7), (24, r + 3), (28, r + 12), (30, r)]
    for t, m in line:
        put(node, t0 + t, m)
    put(("R12", "R9")[b % 2], t0, 0)  # the other node stops

# lead: arps split over R2 (even 32nds) and R1 (odd)
pattern = (0, 1, 2, 3, 4, 3, 2, 1)
for b in range(4, BARS):
    s, t0 = section(b), b * BAR
    tones = chord(b)[1]
    if s == "intro" or (s == "A" and b % 4 in (2, 3)):
        step = 4
    elif s == "B":
        step = 2 if b % 2 else 4
    else:
        step = 0
    for node in ("R2", "R1"):
        put(node, t0, 0)
    if not step:
        continue
    for i, t in enumerate(range(0, 32, step)):
        node = ("R2", "R1")[i % 2]
        up = 12 if (s == "B" and (b // 2) % 2) else 0
        put(node, t0 + t, tones[pattern[i % 8]] + up)

# glitch: hits scattered over all 12, kick on the beats
codes = (K, S, S, H, T, T, O)
for b in range(40, 44):
    for t in range(32):
        if t % 8 == 0:
            put("R7", b * BAR + t, K)
        elif rng.random() < 0.75:
            put(rng.choice(ORDER), b * BAR + t, rng.choice(codes))
    for node in ("R2", "R1", "R9", "R12"):
        ev[node].setdefault(b * BAR, 0)

# outro: a last crash on every node at bar 47, pads ring
for node in ORDER:
    if node not in ("R4", "R3", "R5"):
        put(node, 44 * BAR, 0)
        put(node, 47 * BAR, C)


def voice(node):
    total = BARS * BAR
    times = sorted(t for t in ev[node] if t < total)
    seq = []
    if not times or times[0] > 0:
        seq.append((0, times[0] if times else total))
    for i, t in enumerate(times):
        end = times[i + 1] if i + 1 < len(times) else total
        v = ev[node][t]
        # a drum hit rings by itself; after it the node is silent, so let the hit own its time
        d = end - t
        while d > score.MAX_NOTE_TICKS:
            seq.append((v, score.MAX_NOTE_TICKS))
            v = 0  # the rest of a long gap is silence, never a second hit
            d -= score.MAX_NOTE_TICKS
        seq.append((v, d))
    out = []
    for p, d in seq:  # merge rests
        if p == 0 and out and out[-1][0] == 0 and out[-1][1] + d <= score.MAX_NOTE_TICKS:
            out[-1] = (0, out[-1][1] + d)
        else:
            out.append((p, d))
    return out


INST = {"R2": "pluck", "R1": "pluck", "R5": "string", "R3": "string", "R4": "string", "R9": "bass", "R12": "bass"}
for node in ORDER:
    inst = INST.get(node, "drums")
    seq = [(score.fold(p, inst) if p and not score.is_drum(p) else p, d) for p, d in voice(node)]
    text = score.render(seq, inst)
    n = len(score.parse(text))
    print("# %-4s %-6s %3d entries ticks=%d" % (node, inst, n, score.total_ticks(text)), file=sys.stderr)
    assert n <= score.MAX_NOTES, node
    assert score.total_ticks(text) == BARS * BAR, (node, score.total_ticks(text))
    for line in jingle.commands_for(node, text):
        print(line)
