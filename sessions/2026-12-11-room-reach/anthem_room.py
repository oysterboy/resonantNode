"""Tiến Quân Ca (Văn Cao) for the 12 nodes, melody read from the voice line of the voice-and-piano score typeset by
Johan Schoone (cantorion.org, CC BY-SA 3.0): B-flat major, 4/4, 104 bpm, pickup + 19 bars repeated, 1st/2nd ending.
Harmony is not from the score: each half bar takes the chord among Bb, Eb, F, Gm, Cm that covers most of the melody.
Prints the gateway LOAD lines; no port is touched.
"""
import sys

sys.path.insert(0, "tools/jingle")
import jingle  # noqa: E402
import score  # noqa: E402

BAR = 16
PICKUP = "r:8 r:3 f4:1 g4:3 f4:1"
BODY = [
    "bb4:4 bb4:8 c5:2 bb4:2",
    "d5:4 d5:8 c5:2 bb4:2",
    "g4:4 bb4:4 bb4:2 g4:2 f4:2 d4:2",
    "f4:12 bb4:2 c5:2",
    "d5:4 d5:4 d5:4 c5:2 bb4:2",
    "f5:12 d5:2 bb4:2",
    "c5:4 c5:4 d5:4 a4:2 f4:2",
    "bb4:12 d5:2 eb5:2",
    "f5:4 f5:4 g5:6 f5:2",
    "d5:8 d5:6 c5:2",
    "bb4:4 f4:4 a4:4 a4:2 c5:2",
    "bb4:12 d5:2 eb5:2",
    "f5:4 f5:4 f5:6 f5:2",
    "c5:8 d5:6 c5:2",
    "bb4:4 bb4:4 f4:8",
    "f5:8 d5:8",
    "d5:4 bb4:4 g5:8",
    "d5:10 f5:2 c5:2 f4:2",
    "c5:4 c5:8 bb4:4",
]
ENDING1 = "a4:8 r:3 f4:1 g4:3 f4:1"
ENDING2 = "bb4:16"
BARS = [PICKUP] + BODY + [ENDING1] + BODY + [ENDING2]
NB = len(BARS)
K, S, C = score.DRUMS["k"], score.DRUMS["s"], score.DRUMS["c"]
CHORDS = {"Bb": (10, 2, 5), "Eb": (3, 7, 10), "F": (5, 9, 0), "Gm": (7, 10, 2), "Cm": (0, 3, 7), "C": (0, 4, 7)}  # pitch classes


def bar_notes(text):
    return [(p, d) for p, d in score.parse(text)]


melody = [n for b in BARS for n in bar_notes(b)]


def halves():
    """Per half bar: the chord name, by the melody's sounding ticks on chord tones (ties go to the earlier, Bb first)."""
    out = []
    for b in BARS:
        at, weight = 0, [{}, {}]
        for p, d in bar_notes(b):
            for t in range(at, at + d):
                if p:
                    weight[t // 8][p % 12] = weight[t // 8].get(p % 12, 0) + 1
            at += d
        for w in weight:
            best = max(CHORDS, key=lambda c: sum(w.get(pc, 0) for pc in CHORDS[c]))
            out.append(best if w else (out[-1] if out else "F"))
    return out


# Per half bar, by hand from the score's piano part (bass line) where the melody alone is ambiguous.
BODY_H = ("Bb Bb  Bb Bb  Eb Bb  F F  Bb Gm  F F  F F  Bb Bb  Bb Eb  Bb F  Bb F  Bb Bb  Bb Bb  F F  Bb F  Bb Bb "
          "Eb C  Bb F  F F").split()
H = ["F", "F"] + BODY_H + ["F", "F"] + BODY_H + ["Bb", "Bb"]
assert len(H) == 2 * NB
ROOT = {"Bb": 58, "Eb": 51, "F": 53, "Gm": 55, "Cm": 48, "C": 48}  # octave 3: above the speakers' floor


def voice(idx):
    """A chord tone per half bar: 0 root (bass), 1 third, 2 fifth, held."""
    seq = []
    for i, c in enumerate(H):
        pc = CHORDS[c][idx]
        if idx == 0:
            midi = ROOT[c]
        else:
            midi = 60 + pc if 60 + pc <= 72 else 48 + pc
            midi = midi if midi >= 62 else midi + 12  # D4..C#5: between bass and tune
        if i == 0:
            seq.append((0, 8))  # pickup's first half: silence
        elif seq and seq[-1][0] == midi:
            seq[-1] = (midi, seq[-1][1] + 8)
        else:
            seq.append((midi, 8))
    return seq


def octave_up():
    return [(p + 12 if p else 0, d) for p, d in melody]


def snare():
    seq = [(0, 16)]
    for b in range(1, NB):
        if b in (NB - 1,):
            seq += [(S, 2)] * 4 + [(S, 8)]
        elif b % 4 == 0:
            seq += [(S, 2), (S, 2), (S, 2), (S, 2), (S, 4), (S, 4)]
        else:
            seq += [(S, 4), (S, 2), (S, 2), (S, 4), (S, 4)]
    return seq


def bass_drum(crash):
    seq = [(0, 16)]
    for b in range(1, NB):
        if crash and b in (1, 16, 20, 35, NB - 1):
            seq += [(C, 16)]
        elif crash:
            seq += [(0, 16)]
        else:
            seq += [(K, 8), (K, 8)]
    return seq


def merge(seq):
    out = []
    for p, d in seq:
        if p == 0 and out and out[-1][0] == 0:
            out[-1] = (0, out[-1][1] + d)
        else:
            out.append((p, d))
    return out


parts = [
    ("R2", "brass", melody),
    ("R1", "brass", melody),
    ("R5", "brass", melody),
    ("R3", "flute", octave_up()),
    ("R4", "string", voice(1)),
    ("R8", "string", voice(2)),
    ("R7", "drums", snare()),
    ("R6", "drums", snare()),
    ("R10", "drums", bass_drum(False)),
    ("R11", "drums", bass_drum(True)),
    ("R9", "bass", voice(0)),
    ("R12", "bass", voice(0)),
]
print("# bars=%d chords=%s" % (NB, " ".join(H[2:40])), file=sys.stderr)
for node, inst, seq in parts:
    text = score.render(merge(seq), inst)
    n = len(score.parse(text))
    print("# %-4s %-6s %3d entries ticks=%d" % (node, inst, n, score.total_ticks(text)), file=sys.stderr)
    assert n <= score.MAX_NOTES, node
    assert score.total_ticks(text) == NB * BAR, (node, score.total_ticks(text))
    for line in jingle.commands_for(node, text):
        print(line)
