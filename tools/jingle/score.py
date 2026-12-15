"""The jingle voice text (src/modes/jingle/Score.h) from the host side: build it, count it, checksum it.

A voice is tokens separated by spaces:
- a note `<pitch>[:<ticks>]`: pitch is a..g, an optional # or b and an octave digit (c4 = MIDI 60), or `r` for a
  rest; ticks are sixteenths (4 = a quarter). A note without ticks lasts like the one before it (4 at the start).
- a drum hit `k s h o c t` (kick, snare, closed hat, open hat, crash, tom) with optional `:ticks` like a note: it
  sounds once at its start, its ticks are the time to the next token. Stored as codes 1..6 where a note keeps its
  MIDI number (0 stays the rest), so a voice is still [(midi, ticks)].
- an instrument `@<name>`: takes no time, the last one wins, any position.
Every voice of a piece must have the same total ticks, so the nodes end together.
"""
import re

MIN_MIDI, MAX_MIDI = 36, 100  # kMinMidi / kMaxMidi in Score.h: C2 (65 Hz) to E7 (2.6 kHz)
MAX_NOTES = 320               # kMaxNotes: one voice must fit a node's score
MAX_NOTE_TICKS = 256

# The id is what the node stores and what the checksum sees; the names are the text form.
INSTRUMENTS = {"sine": 0, "flute": 1, "organ": 2, "string": 3, "brass": 4, "reed": 5, "bass": 6, "pluck": 7,
               "bell": 8, "timp": 9, "drums": 10}
DRUMS = {"k": 1, "s": 2, "h": 3, "o": 4, "c": 5, "t": 6}
_DRUM_NAMES = {code: letter for letter, code in DRUMS.items()}

# Lowest pitch worth playing per instrument: a sine is heard from about 140 Hz (MIDI 49) on the node's speaker
# (measured on R12, 2026-12-15, src/modes/jingle/README.md); a wave with harmonics carries lower because the ear
# rebuilds the fundamental from the overtones. A bell's partials sit far above its fundamental, so it stays high.
FOLD_FLOOR = {"sine": 49, "flute": 49, "bell": 60}
_DEFAULT_FLOOR = MIN_MIDI

_SEMI = {"c": 0, "d": 2, "e": 4, "f": 5, "g": 7, "a": 9, "b": 11}
_NAMES = ["c", "c#", "d", "d#", "e", "f", "f#", "g", "g#", "a", "a#", "b"]
_TOKEN = re.compile(r"^([a-gA-G][#b]?\d|[rR]|[kshoct])(?::(\d{1,3}))?$")


def is_drum(midi):
    return midi in _DRUM_NAMES


def name(midi):
    """MIDI number -> pitch text; 0 -> r; a drum code 1..6 -> its letter."""
    if midi == 0:
        return "r"
    if is_drum(midi):
        return _DRUM_NAMES[midi]
    return "%s%d" % (_NAMES[midi % 12], midi // 12 - 1)


def midi_of(text):
    """Pitch text -> MIDI number (0 for a rest, 1..6 for a drum); ValueError when it is not one or out of range."""
    if text in ("r", "R"):
        return 0
    if text in DRUMS:
        return DRUMS[text]
    m = re.match(r"^([a-gA-G])([#b]?)(\d)$", text)
    if not m:
        raise ValueError("not a pitch: " + text)
    value = 12 * (int(m.group(3)) + 1) + _SEMI[m.group(1).lower()] + {"#": 1, "b": -1, "": 0}[m.group(2)]
    if not MIN_MIDI <= value <= MAX_MIDI:
        raise ValueError("outside the speaker's range (%s..%s): %s" % (name(MIN_MIDI), name(MAX_MIDI), text))
    return value


def instrument_id(instrument):
    """Instrument name (or None for sine) -> id; ValueError for an unknown name."""
    if instrument is None:
        return 0
    if instrument not in INSTRUMENTS:
        raise ValueError("unknown instrument: %s (one of %s)" % (instrument, ", ".join(INSTRUMENTS)))
    return INSTRUMENTS[instrument]


def floor_of(instrument):
    return FOLD_FLOOR.get(instrument or "sine", _DEFAULT_FLOOR)


def fold(midi, instrument="sine"):
    """The pitch moved by octaves to between the instrument's floor and MAX_MIDI. Rests and drum codes stay: a MIDI
    pitch of 1..6 (under 10 Hz) never occurs in music, so those values only ever mean a drum hit here."""
    if midi == 0 or is_drum(midi):
        return midi
    low = floor_of(instrument)
    while midi < low:
        midi += 12
    while midi > MAX_MIDI:
        midi -= 12
    return midi


def render(notes, instrument=None):
    """[(midi, ticks)] -> voice text, `@name` first when an instrument is given. Adjacent rests merge; the ticks are
    written only where they change."""
    merged = []
    for midi, ticks in notes:
        if ticks <= 0:
            continue
        if merged and merged[-1][0] == 0 and midi == 0:
            merged[-1] = (0, merged[-1][1] + ticks)
        else:
            merged.append((midi, ticks))
    out, last = [], 4
    if instrument is not None:
        instrument_id(instrument)  # refuse an unknown name here, not on the node
        out.append("@" + instrument)

    def emit(midi, ticks):
        nonlocal last
        out.append(name(midi) + ("" if ticks == last else ":" + str(ticks)))
        last = ticks

    for midi, ticks in merged:
        if is_drum(midi) and ticks > MAX_NOTE_TICKS:
            # A drum hit would sound again on every split piece: the time after the first piece is silence.
            emit(midi, MAX_NOTE_TICKS)
            ticks -= MAX_NOTE_TICKS
            midi = 0
        while ticks > MAX_NOTE_TICKS:  # a very long note is split; a rest is the only place that is silent
            emit(midi, MAX_NOTE_TICKS)
            ticks -= MAX_NOTE_TICKS
        emit(midi, ticks)
    return " ".join(out)


def parse_voice(text):
    """Voice text -> (instrument name, [(midi, ticks)]); ValueError on a bad token (the node refuses the same)."""
    notes, last, instrument = [], 4, "sine"
    for token in text.split():
        if token.startswith("@"):
            instrument_id(token[1:])
            instrument = token[1:]
            continue
        m = _TOKEN.match(token)
        if not m:
            raise ValueError("bad token: " + token)
        ticks = int(m.group(2)) if m.group(2) else last
        if not 1 <= ticks <= MAX_NOTE_TICKS:
            raise ValueError("bad ticks: " + token)
        notes.append((midi_of(m.group(1)), ticks))
        last = ticks
    return instrument, notes


def parse(text):
    """Voice text -> [(midi, ticks)] (the instrument is left out; see parse_voice)."""
    return parse_voice(text)[1]


def instrument_of(text):
    return parse_voice(text)[0]


def total_ticks(text):
    return sum(t for _, t in parse(text))


def checksum_of(notes, instrument=None):
    """Score::checksum over notes and an instrument: 16-bit folded FNV-1a. The instrument id goes in first and only
    when it is not sine, so a sine voice keeps the crc it had before instruments existed."""
    h = 2166136261
    inst = instrument_id(instrument)
    if inst != 0:
        h = ((h ^ inst) * 16777619) & 0xFFFFFFFF
    for midi, ticks in notes:
        for byte in (midi, ticks & 0xFF, ticks >> 8):
            h = ((h ^ byte) * 16777619) & 0xFFFFFFFF
    return ((h >> 16) ^ (h & 0xFFFF)) & 0xFFFF


def checksum(text):
    """The 16 bits JINGLE STATUS reports as crc= for this voice text."""
    instrument, notes = parse_voice(text)
    return checksum_of(notes, instrument)


def parts(text, limit=200):
    """The voice cut into pieces of at most `limit` characters, on token boundaries, for JINGLE LOAD. The instrument
    token (the last one, which wins) goes to the front of part 0: part 0 is what starts a new voice on the node."""
    tokens = text.split()
    insts = [t for t in tokens if t.startswith("@")]
    tokens = ([insts[-1]] if insts else []) + [t for t in tokens if not t.startswith("@")]
    chunks, cur = [], ""
    for token in tokens:
        if cur and len(cur) + 1 + len(token) > limit:
            chunks.append(cur)
            cur = token
        else:
            cur = token if not cur else cur + " " + token
    if cur:
        chunks.append(cur)
    return chunks
