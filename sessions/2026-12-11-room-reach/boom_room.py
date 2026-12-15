"""An original old-school hip-hop sketch for the 12 nodes: E minor, boom-bap break, funk bass riff, horn stabs, a reed
hook. 104 bpm, 53 bars. Break 0-3 (drums), +bass 4-7, verse 8-23, hook 24-31, drum solo 32-39 on all 12 nodes
(every voice may hold drum hits), hook 40-51, last hit 52. Prints the gateway LOAD lines; no port is touched.
"""
import sys

sys.path.insert(0, "tools/jingle")
import jingle  # noqa: E402
import score  # noqa: E402

BAR, BARS = 16, 53
SOLO = (32, 40)
K, S, H, O, C, T = (score.DRUMS[x] for x in "kshoct")


def section(b):
    if b < 4:
        return "intro"
    if b < 8:
        return "bass_in"
    if b < 24:
        return "verse"
    if b < 32 or 40 <= b < 52:
        return "hook"
    if b < 40:
        return "solo"
    return "end"


def brk():
    seq = []
    for b in range(BARS):
        if section(b) == "end":
            seq += [(K, 16)]
        elif section(b) == "solo":
            seq.append((0, 16))
        elif b == 31 or b == 23:
            seq += [(K, 4), (S, 4), (T, 2), (T, 2), (T, 2), (T, 2)]
        elif b % 4 == 3:
            seq += [(K, 4), (S, 3), (K, 3), (K, 2), (S, 2), (S, 2)]
        else:
            seq += [(K, 4), (S, 3), (K, 3), (K, 2), (S, 4)]
    return seq


def hats(offbeat):
    seq = []
    for b in range(BARS):
        s = section(b)
        if offbeat and (b in (8, 24, 40) or s == "end"):
            seq.append((C, 16))
        elif s in ("end", "solo") or (offbeat and s == "intro"):
            seq.append((0, 16))
        elif offbeat:
            seq += [(0, 2), (H, 4), (H, 4), (O if b % 2 else H, 4), (H, 2)]
        else:
            seq += [(H, 4)] * 4
    return seq


def bass():
    one = [(52, 3), (52, 1), (55, 2), (52, 2), (57, 4), (59, 1), (57, 1), (55, 2)]
    two = [(52, 6), (50, 2), (52, 4), (55, 4)]
    seq = []
    for b in range(BARS):
        s = section(b)
        if s == "end":
            seq.append((40 + 12, 16))
        elif s in ("intro", "solo"):
            seq.append((0, 16))
        else:
            seq += one if b % 2 == 0 else two
    return seq


EM, A7 = (64, 67, 74), (61, 67, 73)


def horns(i):
    cell = [(EM[i], 2), (0, 4), (EM[i], 2), (0, 8), (0, 10), (A7[i], 2), (0, 2), (A7[i], 2)]
    seq = []
    for b in range(0, BARS - 1, 2):
        s = section(b)
        if s == "hook" or (s == "verse" and b % 4 == 0):
            seq += cell
        else:
            seq.append((0, 32))
    seq.append((EM[i], 16))
    return seq


def hook():
    riff = [(71, 2), (69, 2), (67, 2), (64, 4), (0, 2), (62, 2), (64, 2), (67, 3), (64, 3), (62, 2), (64, 8)]
    seq = []
    for b in range(0, BARS - 1, 2):
        seq += riff if section(b) == "hook" else [(0, 32)]
    seq.append((64, 16))
    return seq


ORDER = ["R2", "R1", "R5", "R3", "R4", "R8", "R7", "R6", "R11", "R9", "R10", "R12"]  # front to back
BREAK = ["R7", "R6", "R10", "R9"]
HATS = ["R8", "R11"]
FRONT, BACK = ["R2", "R1", "R5", "R3"], ["R11", "R9", "R10", "R12"]


def solo_grid():
    """{node: [drum code or 0 per sixteenth]} over the 8 solo bars."""
    n = (SOLO[1] - SOLO[0]) * BAR
    g = {node: [0] * n for node in ORDER}

    def hit(node, t, code):
        g[node][t] = code

    # bar 0: the break alone, hats in 8ths
    for node in BREAK:
        for t, c in ((0, K), (4, S), (7, K), (10, K), (12, S), (14, S), (15, S)):
            hit(node, t, c)
    for t in range(0, 16, 2):
        hit("R8", t, H)
    # bar 1: snare call from the front, answer from the back, kick under it
    for i, t in enumerate(range(16, 32)):
        group = FRONT if (i // 4) % 2 == 0 else BACK
        for node in group:
            hit(node, t, S)
    for t in (16, 24):
        for node in ("R7", "R6"):
            hit(node, t, K)
    # bars 2-3: a tom runs front to back, back to front, front to back; kick on every beat
    path = ORDER + ORDER[::-1] + ORDER
    for i, t in enumerate(range(32, 64)):
        hit(path[i], t, T)
    for t in range(32, 64, 4):
        for node in ("R7", "R6"):
            hit(node, t, K)
    # bar 4: double time break, hats in 16ths split over two nodes
    for t in range(64, 80):
        hit(HATS[t % 2], t, H)
    for i, t in enumerate(range(64, 80, 2)):
        for node in BREAK:
            hit(node, t, K if i % 2 == 0 else S)
    # bar 5: a snare sweep circling the room, kick on 1 and 3
    for i, t in enumerate(range(80, 96)):
        hit(ORDER[i % 12], t, S)
    for t in (80, 88):
        for node in BREAK:
            if g[node][t] == 0:
                hit(node, t, K)
    # bar 6: everyone: snare 8ths, then 16ths
    # (half the room per hit, alternating: the whole room on one beat peaks the 6 A supply)
    for i, node in enumerate(ORDER):
        for t in list(range(96, 104, 2)) + list(range(104, 112)):
            if (t // (2 if t < 104 else 1)) % 2 == i % 2:
                hit(node, t, S)
    # bar 7: three stop hits (crash on all), a breath, kick-kick-snare pickup into the hook
    for node in ORDER:
        for t in (112, 115, 118):
            hit(node, t, C if node in ("R6", "R11") else K)  # the long white flash on two nodes only
        for t, c in ((122, K), (123, K), (124, S), (126, S), (127, S)):
            hit(node, t, c)
    return g


def splice(seq, node, grid):
    """The voice with the solo bars (rests in `seq`) replaced by the node's solo hits."""
    a, b = SOLO[0] * BAR, SOLO[1] * BAR
    out, at = [], 0
    for p, d in seq:
        s, e = at, at + d
        at = e
        if e <= a or s >= b:
            out.append((p, d))
            continue
        assert p == 0, (node, s, p)  # only rests may overlap the solo
        if s < a:
            out.append((0, a - s))
        if s <= a < e or s < b <= e:
            pass
        if s <= a:
            hits = grid[node]
            run = []
            for i, c in enumerate(hits):
                if c or not run:
                    run.append([c, 1])
                else:
                    run[-1][1] += 1
            out += [(c, d) for c, d in run]
        if e > b:
            out.append((0, e - b))
    return out


def merge(seq):
    """Neighbouring rests as one entry."""
    out = []
    for p, d in seq:
        if p == 0 and out and out[-1][0] == 0:
            out[-1] = (0, out[-1][1] + d)
        else:
            out.append((p, d))
    return out


parts = [
    ("R2", "brass", horns(2)),
    ("R1", "brass", horns(1)),
    ("R5", "brass", horns(0)),
    ("R3", "reed", hook()),
    ("R4", "bass", bass()),
    ("R8", "drums", hats(False)),
    ("R11", "drums", hats(True)),
    ("R7", "drums", brk()),
    ("R6", "drums", brk()),
    ("R10", "drums", brk()),
    ("R9", "drums", brk()),
    ("R12", "bass", bass()),
]
GRID = solo_grid()
for node, inst, seq in parts:
    text = score.render(merge(splice(seq, node, GRID)), inst)
    n = len(score.parse(text))
    print("# %-4s %-6s %3d entries ticks=%d" % (node, inst, n, score.total_ticks(text)), file=sys.stderr)
    assert n <= score.MAX_NOTES, node
    assert score.total_ticks(text) == BARS * BAR, (node, score.total_ticks(text))
    for line in jingle.commands_for(node, text):
        print(line)
