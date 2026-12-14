"""The pieces the room plays, as voices: [(role, [(midi, ticks), ...])], every voice the same total ticks.

Twelve voices each (one per node, in the order of --nodes); a piece with fewer nodes drops voices from the end, so the
roles are ordered from the most important (the tune) to the least (the sleigh bells).
Add a piece: write a function that returns the voices and put it in SONGS. Or play any MIDI file instead
(`jingle.py play --midi file.mid`).
"""
from score import midi_of, fold

Q = 4  # ticks in a quarter note (a tick is a sixteenth)
BAR = 16


def n(text, ticks):
    return (midi_of(text), ticks)


def rest(ticks):
    return (0, ticks)


def up(notes, semitones):
    return [(fold(m + semitones) if m else 0, t) for m, t in notes]


# ---------------------------------------------------------------------------------------------------------------
# Jingle Bells (James Lord Pierpont, 1857; public domain): the chorus twice, 16 bars of 4/4 in C.
# ---------------------------------------------------------------------------------------------------------------
_MELODY_BARS = [
    [("e5", 4), ("e5", 4), ("e5", 8)],
    [("e5", 4), ("e5", 4), ("e5", 8)],
    [("e5", 4), ("g5", 4), ("c5", 6), ("d5", 2)],
    [("e5", 16)],
    [("f5", 4), ("f5", 4), ("f5", 6), ("f5", 2)],
    [("f5", 4), ("e5", 4), ("e5", 4), ("e5", 2), ("e5", 2)],
    [("e5", 4), ("d5", 4), ("d5", 4), ("e5", 4)],
    [("d5", 8), ("g5", 8)],
    [("e5", 4), ("e5", 4), ("e5", 8)],
    [("e5", 4), ("e5", 4), ("e5", 8)],
    [("e5", 4), ("g5", 4), ("c5", 6), ("d5", 2)],
    [("e5", 16)],
    [("f5", 4), ("f5", 4), ("f5", 6), ("f5", 2)],
    [("f5", 4), ("e5", 4), ("e5", 4), ("e5", 2), ("e5", 2)],
    [("g5", 4), ("g5", 4), ("f5", 4), ("d5", 4)],
    [("c5", 16)],
]
# The chord under each half bar.
_CHORDS = list("CCCC" "CGCC" "FFFC" "CGGG" "CCCC" "CGCC" "FFFC" "GGCC")
_ROOT = {"C": "c", "F": "f", "G": "g"}
_THIRD = {"C": "e", "F": "a", "G": "b"}
_FIFTH = {"C": "g", "F": "c", "G": "d"}


def _pitch(letter, octave):
    return n("%s%d" % (letter, octave), 0)[0]


def _chord_tone(table, chord, octave):
    letter = table[chord]
    # The fifth of F is c, and the third of G is b: they sit in the next octave up from the chord's root octave.
    root = _ROOT[chord]
    wrap = 1 if "cdefgab".index(letter) < "cdefgab".index(root) else 0
    return _pitch(letter, octave + wrap)


def _diatonic_third_below(midi):
    scale = [0, 2, 4, 5, 7, 9, 11]
    octave, pc = divmod(midi, 12)
    idx = scale.index(pc)  # the tune stays on the white keys of C
    idx -= 2
    if idx < 0:
        idx += 7
        octave -= 1
    return octave * 12 + scale[idx]


def jingle_bells():
    melody = [n(p, t) for bar in _MELODY_BARS for p, t in bar]
    voices = []
    # The tune hops from node to node, a bar at a time: it goes round the room.
    for who in range(4):
        seq = []
        for b, bar in enumerate(_MELODY_BARS):
            if b % 4 == who:
                seq.extend(n(p, t) for p, t in bar)
            else:
                seq.append(rest(BAR))
        voices.append(("tune, bars %d mod 4" % who, seq))
    voices.append(("tune, an octave up, all the way", up(melody, 12)))
    voices.append(("harmony, a third below the tune", [(_diatonic_third_below(m) if m else 0, t) for m, t in melody]))
    third, fifth, bass_root, bass_fifth = [], [], [], []
    for chord in _CHORDS:
        third += [(_chord_tone(_THIRD, chord, 4), 8)]
        fifth += [(_chord_tone(_FIFTH, chord, 4), 8)]
        bass_root += [(_pitch(_ROOT[chord], 3), 4), rest(4)]
        bass_fifth += [rest(4), (_chord_tone(_FIFTH, chord, 3), 4)]
    voices.append(("chord, the third", third))
    voices.append(("chord, the fifth", fifth))
    voices.append(("bass, beats 1 and 3 (the root)", bass_root))
    voices.append(("bass, beats 2 and 4 (the fifth)", bass_fifth))
    bell_a, bell_b = [], []
    for _ in range(len(_MELODY_BARS) * 4):  # per beat: the sleigh bells, off the beat
        bell_a += [rest(2), n("c6", 1), rest(1)]
        bell_b += [rest(3), n("e6", 1)]
    voices.append(("sleigh bells, the 'and'", bell_a))
    voices.append(("sleigh bells, the 'a'", bell_b))
    return voices, 130


# ---------------------------------------------------------------------------------------------------------------
# Star Trek, in the spirit of: NOT the real theme. The tune below is an invention (a rising fanfare over a chord that
# the room builds one node at a time); the real melody is not in this file because it is not public domain and I did
# not trust my memory of it. Replace it by a MIDI file of the theme: `jingle.py play --midi theme.mid`.
# ---------------------------------------------------------------------------------------------------------------
_LADDER = ["d3", "a3", "d4", "e4", "f#4", "a4", "b4", "d5", "e5", "f#5", "a5", "d6"]
_PADS = {
    "D": ["d3", "a3", "d4", "e4", "f#4", "a4", "b4", "d5", "e5"],
    "G": ["g3", "d4", "g4", "a4", "b4", "d5", "e5", "g5", "b5"],
    "A": ["a3", "e4", "a4", "b4", "c#5", "e5", "f#5", "a5", "c#6"],
}
_TOP = {"D": ("a5", "d6"), "G": ("b5", "d6"), "A": ("c#6", "e6")}
_FANFARE = [
    [("a4", 6), ("d5", 2), ("f#5", 8)],
    [("e5", 6), ("d5", 2), ("a4", 8)],
    [("b4", 6), ("e5", 2), ("g5", 8)],
    [("f#5", 6), ("e5", 2), ("d5", 8)],
    [("e5", 4), ("f#5", 4), ("a5", 4), ("c#6", 4)],
    [("e6", 16)],
    [("a5", 8), ("d6", 8)],
    [("d6", 16)],
]
_SECTIONS = [("D", 2), ("G", 2), ("A", 2), ("D", 2)]  # chord, bars: bars 5 to 12


def star_trek():
    voices = []
    fan = [n(p, t) for bar in _FANFARE for p, t in bar]
    for k in range(12):
        enter = 4 * k
        seq = [rest(enter), n(_LADDER[k], 4 * BAR - enter)]  # the build: each node joins a beat after the last
        if k < 9:
            for chord, bars in _SECTIONS:
                seq.append(n(_PADS[chord][k], bars * BAR))
            voices.append(("pad %d" % (k + 1), seq))
        elif k == 9:
            voices.append(("fanfare", seq + fan))
        elif k == 10:
            voices.append(("fanfare, an octave up", seq + up(fan, 12)))
        else:
            shimmer = []
            for chord, bars in _SECTIONS:
                low, high = _TOP[chord]
                shimmer += [n(low, 1), n(high, 1)] * (bars * BAR // 2)
            voices.append(("shimmer", seq + shimmer))
    return voices, 76


SONGS = {
    "jingle": ("Jingle Bells, polyphonic: the tune goes round the room", jingle_bells),
    "startrek": ("Star Trek, in the spirit of (a placeholder, not the theme: see songs.py)", star_trek),
}
