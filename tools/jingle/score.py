"""The jingle voice text (src/modes/jingle/Score.h) from the host side: build it, count it, checksum it.

A voice is notes separated by spaces, each `<pitch>[:<ticks>]`; pitch is a..g, an optional # or b and an octave
digit (c4 = MIDI 60), or `r` for a rest; ticks are sixteenths (4 = a quarter). A note without ticks lasts like the
one before it (4 at the start). Every voice of a piece must have the same total ticks, so the nodes end together.
"""
import re

MIN_MIDI, MAX_MIDI = 44, 100  # kMinMidi / kMaxMidi in Score.h: about 104 Hz to 2.6 kHz
MAX_NOTES = 320               # kMaxNotes: one voice must fit a node's score
MAX_NOTE_TICKS = 256

_SEMI = {"c": 0, "d": 2, "e": 4, "f": 5, "g": 7, "a": 9, "b": 11}
_NAMES = ["c", "c#", "d", "d#", "e", "f", "f#", "g", "g#", "a", "a#", "b"]
_TOKEN = re.compile(r"^([a-gA-G][#b]?\d|[rR])(?::(\d{1,3}))?$")


def name(midi):
    """MIDI number -> pitch text; 0 -> r."""
    if midi == 0:
        return "r"
    return "%s%d" % (_NAMES[midi % 12], midi // 12 - 1)


def midi_of(text):
    """Pitch text -> MIDI number (0 for a rest); ValueError when it is not one or out of the speaker's range."""
    if text in ("r", "R"):
        return 0
    m = re.match(r"^([a-gA-G])([#b]?)(\d)$", text)
    if not m:
        raise ValueError("not a pitch: " + text)
    value = 12 * (int(m.group(3)) + 1) + _SEMI[m.group(1).lower()] + {"#": 1, "b": -1, "": 0}[m.group(2)]
    if not MIN_MIDI <= value <= MAX_MIDI:
        raise ValueError("outside the speaker's range (%s..%s): %s" % (name(MIN_MIDI), name(MAX_MIDI), text))
    return value


def fold(midi):
    """The pitch moved by octaves into the speaker's range (rests stay)."""
    if midi == 0:
        return 0
    while midi < MIN_MIDI:
        midi += 12
    while midi > MAX_MIDI:
        midi -= 12
    return midi


def render(notes):
    """[(midi, ticks)] -> voice text. Adjacent rests merge; the ticks are written only where they change."""
    merged = []
    for midi, ticks in notes:
        if ticks <= 0:
            continue
        if merged and merged[-1][0] == 0 and midi == 0:
            merged[-1] = (0, merged[-1][1] + ticks)
        else:
            merged.append((midi, ticks))
    out, last = [], 4
    for midi, ticks in merged:
        while ticks > MAX_NOTE_TICKS:  # a very long note is split; a rest is the only place that is silent
            out.append(name(midi) + ":" + str(MAX_NOTE_TICKS))
            ticks -= MAX_NOTE_TICKS
            last = MAX_NOTE_TICKS
        out.append(name(midi) + ("" if ticks == last else ":" + str(ticks)))
        last = ticks
    return " ".join(out)


def parse(text):
    """Voice text -> [(midi, ticks)]; ValueError on a bad token (the node refuses the same ones)."""
    notes, last = [], 4
    for token in text.split():
        m = _TOKEN.match(token)
        if not m:
            raise ValueError("bad token: " + token)
        ticks = int(m.group(2)) if m.group(2) else last
        if not 1 <= ticks <= MAX_NOTE_TICKS:
            raise ValueError("bad ticks: " + token)
        notes.append((midi_of(m.group(1)), ticks))
        last = ticks
    return notes


def total_ticks(text):
    return sum(t for _, t in parse(text))


def checksum(text):
    """The 16 bits JINGLE STATUS reports as crc= (Score::checksum)."""
    h = 2166136261
    for midi, ticks in parse(text):
        for byte in (midi, ticks & 0xFF, ticks >> 8):
            h = ((h ^ byte) * 16777619) & 0xFFFFFFFF
    return ((h >> 16) ^ (h & 0xFFFF)) & 0xFFFF


def parts(text, limit=200):
    """The voice cut into pieces of at most `limit` characters, on token boundaries, for JINGLE LOAD."""
    chunks, cur = [], ""
    for token in text.split():
        if cur and len(cur) + 1 + len(token) > limit:
            chunks.append(cur)
            cur = token
        else:
            cur = token if not cur else cur + " " + token
    if cur:
        chunks.append(cur)
    return chunks
