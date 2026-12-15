"""An original drum and bass sketch for the 12 nodes: D minor, Dm-Bb-F-C (2 bars each), 174 bpm, 66 bars.
Intro 0-15 (pad, arp from 8, riser 14-15), drop 16-47, break 48-55 (riser 54-55), drop 56-63, end 64-65.
Prints the gateway LOAD lines; no port is touched.
"""
import sys

sys.path.insert(0, "tools/jingle")
import jingle  # noqa: E402
import score  # noqa: E402

BAR = 16
BARS = 66
K, S, H, O, C, T = (score.DRUMS[x] for x in "kshoct")
CHORDS = [  # (pad low, mid, top), arp tones, bass root
    ((62, 65, 69), (74, 77, 81, 86), 50),  # Dm
    ((62, 65, 70), (70, 74, 77, 82), 46),  # Bb
    ((60, 65, 69), (77, 81, 84, 89), 53),  # F
    ((60, 64, 67), (72, 76, 79, 84), 48),  # C
]


def chord(bar):
    return CHORDS[(bar // 2) % 4]


def drop(bar):
    return 16 <= bar < 48 or 56 <= bar < 64


def pad(i):
    seq = [(chord(b)[0][i], 2 * BAR) for b in range(0, 64, 2)]
    return seq + [((62, 65, 69)[i], 2 * BAR)]


def arp(phase):
    """8ths over the chord, the even ones on one node and the odd on the other (phase 0/1)."""
    order = (0, 2, 1, 2, 3, 2, 1, 2)
    seq = []
    for b in range(BARS):
        if not 8 <= b < 64:
            seq.append((0, BAR))
            continue
        tones = chord(b)[1]
        for e in range(phase, 8, 2):
            seq.append((tones[order[e]], 4))
    # node 1 starts an 8th late: shift by putting a 2-tick rest first and trimming the end
    if phase == 1:
        seq = [(0, 2)] + seq
        last = seq[-1]
        seq[-1] = (last[0], last[1] - 2)
    return seq


def brk():
    seq = []
    for b in range(BARS):
        if not drop(b):
            seq.append((0, BAR))
        elif b % 8 == 7:
            seq += [(K, 4), (S, 4), (S, 2), (K, 2), (S, 2), (S, 2)]
        elif b % 4 == 3:
            seq += [(K, 4), (S, 6), (K, 2), (S, 2), (S, 2)]
        else:
            seq += [(K, 4), (S, 6), (K, 2), (S, 4)]
    return seq


def hats():
    seq = []
    for b in range(BARS):
        if drop(b) or 8 <= b < 16:
            seq += [(0, 2), (H, 4), (H, 4), (O if b % 2 else H, 4), (H, 2)]
        else:
            seq.append((0, BAR))
    return seq


def perc():
    """Crash on each drop's first bar and every 8 bars in it; snare riser into each drop; a last crash."""
    seq = []
    b = 0
    while b < BARS:
        if b in (14, 54):
            seq += [(S, 4)] * 4 + [(S, 2)] * 4 + [(S, 1)] * 4 + [(T, 1)] * 4  # quarters, 8ths, 16ths, toms
            b += 2
            continue
        if b == 64 or (drop(b) and b % 8 == 0):
            seq.append((C, BAR))
        else:
            seq.append((0, BAR))
        b += 1
    return seq


def bass():
    seq = []
    for b in range(0, BARS, 2):
        if drop(b):
            r = chord(b)[2]
            seq += [(r, 10), (r, 6), (r, 8), (r + 12, 6), (0, 2)]
        else:
            seq.append((0, 2 * BAR))
    return seq


def fix_len(seq, inst):
    total = sum(d for _p, d in seq)
    assert total <= BARS * BAR, (inst, total)
    if total < BARS * BAR:
        seq.append((0, BARS * BAR - total))
    return seq


parts = [
    ("R2", "pluck", arp(0)),
    ("R1", "pluck", arp(1)),
    ("R5", "string", pad(2)),
    ("R3", "string", pad(1)),
    ("R4", "string", pad(0)),
    ("R8", "drums", hats()),
    ("R7", "drums", brk()),
    ("R6", "drums", brk()),
    ("R10", "drums", brk()),
    ("R11", "drums", perc()),
    ("R9", "bass", bass()),
    ("R12", "bass", bass()),
]
for node, inst, seq in parts:
    seq = fix_len(seq, node)
    text = score.render(seq, inst)
    n = len(score.parse(text))
    print("# %-4s %-6s %3d entries ticks=%d" % (node, inst, n, score.total_ticks(text)), file=sys.stderr)
    assert n <= score.MAX_NOTES, node
    assert score.total_ticks(text) == BARS * BAR, node
    for line in jingle.commands_for(node, text):
        print(line)
