"""An original old-school hip-hop sketch for the 12 nodes: E minor, boom-bap break, funk bass riff, horn stabs, a reed
hook. 104 bpm, 49 bars. Break 0-3 (drums), +bass 4-7, verse 8-23, hook 24-31, breakdown 32-35 (drums, tom fill),
hook 36-47, last hit 48. Prints the gateway LOAD lines; no port is touched.
"""
import sys

sys.path.insert(0, "tools/jingle")
import jingle  # noqa: E402
import score  # noqa: E402

BAR, BARS = 16, 49
K, S, H, O, C, T = (score.DRUMS[x] for x in "kshoct")


def section(b):
    if b < 4:
        return "intro"
    if b < 8:
        return "bass_in"
    if b < 24:
        return "verse"
    if b < 32 or 36 <= b < 48:
        return "hook"
    if b < 36:
        return "breakdown"
    return "end"


def brk():
    seq = []
    for b in range(BARS):
        if section(b) == "end":
            seq += [(K, 16)]
        elif b == 35 or b == 23:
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
        if offbeat and (b in (8, 24, 36) or s == "end"):
            seq.append((C, 16))
        elif s == "end" or (offbeat and s in ("intro", "breakdown")):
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
        elif s in ("intro", "breakdown"):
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
for node, inst, seq in parts:
    text = score.render(merge(seq), inst)
    n = len(score.parse(text))
    print("# %-4s %-6s %3d entries ticks=%d" % (node, inst, n, score.total_ticks(text)), file=sys.stderr)
    assert n <= score.MAX_NOTES, node
    assert score.total_ticks(text) == BARS * BAR, (node, score.total_ticks(text))
    for line in jingle.commands_for(node, text):
        print(line)
