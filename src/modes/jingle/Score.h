#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/*
Score / Player (jingle mode): one voice of a piece of music, and the clock that plays it.

A voice is text, so the radio carries it as an ordinary command line: notes separated by spaces, each
`<pitch>[:<ticks>]`. Pitch is a letter a..g, an optional `#` or `b`, and an octave digit (c4 = middle C = MIDI 60);
`r` is a rest. Ticks are sixteenths: 4 = a quarter note. A note without `:<ticks>` lasts as long as the one before
it (4 at the start). `e5:4 e5 e5:8 r:4 g5` is a legal voice. Every voice of a piece has the same total ticks, so
the nodes end together.

`@<name>` sets the voice's instrument (Instruments.h; it takes no time, the last one wins), and `k s h o c t` are drum
hits (kick, snare, closed hat, open hat, crash, tom) with ticks like a note: a hit sounds once at its start, its ticks
are the time to the next token. A hit is stored as a note code 1..6 in the midi byte, below every pitch.

Pure: no Arduino, no radio, no output device; host-tested in test/test_jingle_score.
Owns: the notes of one voice, and which note sounds at a given time.
Does not: make a sound (JingleApp sets the tone), send or receive (NodeNet), choose which node plays which voice
(the host tool tools/jingle/jingle.py does).
*/
namespace jingle {

constexpr size_t kMaxNotes = 320;
// C2 (65 Hz) to E7 (2.6 kHz). The small speaker carries a sine only from about 140 Hz (R12 by ear, 2026-12-15,
// bench/sessions/2026-12-11-room-reach/notes.md), but an instrument with overtones is heard lower: the ear takes the
// fundamental from them. The host folds each voice to its instrument's floor (tools/jingle/score.py).
constexpr uint8_t kMinMidi = 36;
constexpr uint8_t kMaxMidi = 100;
constexpr uint16_t kMaxNoteTicks = 256;

// Drum hits in a note's midi byte: 0 is the rest, every pitch is kMinMidi or above.
enum DrumCode : uint8_t {
    kDrumNone = 0,
    kDrumKick = 1,
    kDrumSnare = 2,
    kDrumHat = 3,
    kDrumOpenHat = 4,
    kDrumCrash = 5,
    kDrumTom = 6,
};
constexpr uint8_t kDrumCount = 7;  // codes 1..6
inline bool isDrum(uint8_t midi) {
    return midi >= kDrumKick && midi < kDrumCount;
}

// The instrument of a voice (Instruments.h holds what each sounds like). The id is stored and checksummed.
constexpr uint8_t kInstrumentCount = 11;
inline const char* instrumentName(uint8_t id) {
    static const char* const kNames[kInstrumentCount] = {"sine", "flute", "organ", "string", "brass", "reed",
                                                         "bass", "pluck", "bell",  "timp",   "drums"};
    return id < kInstrumentCount ? kNames[id] : "sine";
}
inline bool parseInstrument(const char* text, size_t len, uint8_t& id) {
    for (uint8_t i = 0; i < kInstrumentCount; ++i) {
        const char* name = instrumentName(i);
        if (strlen(name) == len && strncmp(name, text, len) == 0) {
            id = i;
            return true;
        }
    }
    return false;
}

struct Note {
    uint8_t midi = 0;  // 0 = rest
    uint16_t ticks = 0;
};

// Equal temperament, A4 = 440 Hz. Rounded to whole hertz: the tone device takes integers, and the error (<0.5 Hz at
// 100 Hz, 0.2 cents at 1 kHz) is below what the speaker's own resonances do to the pitch.
inline uint32_t midiToHz(uint8_t midi) {
    // 440 * 2^((m - 69) / 12) from a table of the twelve semitones of the top octave, halved per octave down.
    static const float kOctave[12] = {4186.009f, 4434.922f, 4698.636f, 4978.032f, 5274.041f, 5587.652f,
                                      5919.911f, 6271.927f, 6644.875f, 7040.000f, 7458.620f, 7902.133f};
    const unsigned octave = midi / 12;  // MIDI 60 = c4 = octave index 5 here (octave 4 + 1)
    const float top = kOctave[midi % 12];
    const unsigned shift = 9 - octave;  // MIDI 108 (c8) is octave index 9: 4186 Hz
    return static_cast<uint32_t>(top / static_cast<float>(1u << shift) + 0.5f);
}

// One token's pitch (`c4`, `f#3`, `bb5`, `r`, or a drum `k s h o c t`): the MIDI number, 0 for a rest, a DrumCode
// for a hit; false when it is none of these.
inline bool parsePitch(const char* text, size_t len, uint8_t& midi) {
    if (len == 1) {
        static const char kDrums[] = "kshoct";  // in DrumCode order from 1
        const char c = (text[0] >= 'A' && text[0] <= 'Z') ? static_cast<char>(text[0] - 'A' + 'a') : text[0];
        if (c == 'r') {
            midi = 0;
            return true;
        }
        const char* at = strchr(kDrums, c);
        if (c != '\0' && at != nullptr) {
            midi = static_cast<uint8_t>(kDrumKick + (at - kDrums));
            return true;
        }
        return false;
    }
    if (len < 2 || len > 3) {
        return false;
    }
    char letter = text[0];
    if (letter >= 'A' && letter <= 'G') {
        letter = static_cast<char>(letter - 'A' + 'a');
    }
    static const int8_t kSemitone[7] = {9, 11, 0, 2, 4, 5, 7};  // a b c d e f g
    if (letter < 'a' || letter > 'g') {
        return false;
    }
    int semitone = kSemitone[letter - 'a'];
    size_t i = 1;
    if (text[i] == '#') {
        ++semitone;
        ++i;
    } else if (text[i] == 'b') {
        --semitone;
        ++i;
    }
    if (i + 1 != len || text[i] < '0' || text[i] > '9') {
        return false;
    }
    const int value = 12 * (text[i] - '0' + 1) + semitone;
    if (value < kMinMidi || value > kMaxMidi) {
        return false;
    }
    midi = static_cast<uint8_t>(value);
    return true;
}

class Score {
public:
    void clear() {
        _count = 0;
        _totalTicks = 0;
        _lastTicks = 4;
        _instrument = 0;
    }

    // Appends the notes of `text`. All or nothing: a bad token or a full score leaves the score as it was.
    bool append(const char* text) {
        if (text == nullptr) {
            return false;
        }
        const size_t countBefore = _count;
        const uint32_t ticksBefore = _totalTicks;
        const uint16_t lastBefore = _lastTicks;
        const uint8_t instrumentBefore = _instrument;
        const char* p = text;
        while (*p != '\0') {
            while (*p == ' ') {
                ++p;
            }
            if (*p == '\0') {
                break;
            }
            const char* end = p;
            while (*end != '\0' && *end != ' ') {
                ++end;
            }
            if (!appendToken(p, static_cast<size_t>(end - p))) {
                _count = countBefore;
                _totalTicks = ticksBefore;
                _lastTicks = lastBefore;
                _instrument = instrumentBefore;
                return false;
            }
            p = end;
        }
        return true;
    }

    // The voice as bytes for storage (JINGLE SAVE): midi, ticks low, ticks high per note. Returns the length, 0 when
    // `capacity` is too small.
    static constexpr size_t kBytesPerNote = 3;
    size_t toBytes(uint8_t* out, size_t capacity) const {
        if (capacity < _count * kBytesPerNote) {
            return 0;
        }
        for (size_t i = 0; i < _count; ++i) {
            out[i * kBytesPerNote] = _notes[i].midi;
            out[i * kBytesPerNote + 1] = static_cast<uint8_t>(_notes[i].ticks & 0xFF);
            out[i * kBytesPerNote + 2] = static_cast<uint8_t>(_notes[i].ticks >> 8);
        }
        return _count * kBytesPerNote;
    }
    // Replaces the voice by stored bytes. All or nothing: anything a typed voice could not hold (a pitch outside the
    // range, ticks 0 or above kMaxNoteTicks, a cut-off note, too many notes) refuses the lot and clears the score.
    bool fromBytes(const uint8_t* in, size_t len) {
        clear();
        if (in == nullptr || len % kBytesPerNote != 0 || len / kBytesPerNote > kMaxNotes) {
            return false;
        }
        for (size_t i = 0; i < len / kBytesPerNote; ++i) {
            const uint8_t midi = in[i * kBytesPerNote];
            const uint16_t ticks = static_cast<uint16_t>(in[i * kBytesPerNote + 1] | (in[i * kBytesPerNote + 2] << 8));
            if ((midi != 0 && !isDrum(midi) && (midi < kMinMidi || midi > kMaxMidi)) || ticks == 0 ||
                ticks > kMaxNoteTicks) {
                clear();
                return false;
            }
            _notes[_count].midi = midi;
            _notes[_count].ticks = ticks;
            ++_count;
            _totalTicks += ticks;
            _lastTicks = ticks;
        }
        return true;
    }

    size_t size() const { return _count; }
    uint32_t totalTicks() const { return _totalTicks; }
    const Note& at(size_t i) const { return _notes[i]; }
    uint8_t instrument() const { return _instrument; }
    // Stored apart from the notes (its own NVS key), so a voice saved before instruments existed still loads.
    bool setInstrument(uint8_t id) {
        if (id >= kInstrumentCount) {
            return false;
        }
        _instrument = id;
        return true;
    }

    // 16 bits of FNV-1a over the instrument and the notes: the sender compares it with the voice it meant to send
    // (JINGLE STATUS), since a broadcast part can be lost. The plain sine is left out, so a voice without `@` keeps
    // the checksum it had before instruments existed.
    uint16_t checksum() const {
        uint32_t h = 2166136261u;
        if (_instrument != 0) {
            h = (h ^ _instrument) * 16777619u;
        }
        for (size_t i = 0; i < _count; ++i) {
            h = (h ^ _notes[i].midi) * 16777619u;
            h = (h ^ (_notes[i].ticks & 0xFF)) * 16777619u;
            h = (h ^ (_notes[i].ticks >> 8)) * 16777619u;
        }
        return static_cast<uint16_t>((h >> 16) ^ (h & 0xFFFF));
    }

private:
    bool appendToken(const char* token, size_t len) {
        if (token[0] == '@') {
            return parseInstrument(token + 1, len - 1, _instrument);
        }
        size_t pitchLen = len;
        uint32_t ticks = _lastTicks;
        const char* colon = static_cast<const char*>(memchr(token, ':', len));
        if (colon != nullptr) {
            pitchLen = static_cast<size_t>(colon - token);
            const size_t digits = len - pitchLen - 1;
            if (digits == 0 || digits > 3) {
                return false;
            }
            ticks = 0;
            for (const char* d = colon + 1; d < token + len; ++d) {
                if (*d < '0' || *d > '9') {
                    return false;
                }
                ticks = ticks * 10 + static_cast<uint32_t>(*d - '0');
            }
            if (ticks == 0 || ticks > kMaxNoteTicks) {
                return false;
            }
        }
        uint8_t midi = 0;
        if (!parsePitch(token, pitchLen, midi) || _count >= kMaxNotes) {
            return false;
        }
        _notes[_count].midi = midi;
        _notes[_count].ticks = static_cast<uint16_t>(ticks);
        ++_count;
        _totalTicks += ticks;
        _lastTicks = static_cast<uint16_t>(ticks);
        return true;
    }

    Note _notes[kMaxNotes];
    size_t _count = 0;
    uint32_t _totalTicks = 0;
    uint16_t _lastTicks = 4;
    uint8_t _instrument = 0;
};

// The clock of one voice. start() fixes when tick 0 is (in the future, so every node can start on the same beat);
// update(now) moves to the note that belongs to `now`, and sounding() / midi() say what the output should do.
// Times are 32-bit milliseconds compared by their signed difference (timing/TimingUtils.h), so the wrap is safe.
class Player {
public:
    // tickUs: the length of one tick in microseconds (15,000,000 / bpm for sixteenths).
    void start(const Score& score, uint32_t startMs, uint32_t tickUs) {
        _score = &score;
        _startMs = startMs;
        _tickUs = tickUs;
        _index = 0;
        _noteStartTick = 0;
        _running = score.size() > 0 && tickUs > 0;
        _sounding = false;
        _midi = 0;
        _noteSerial = 0;
        _noteSoundingMs = 0;
        _lastIndex = static_cast<size_t>(-1);
    }
    void stop() {
        _running = false;
        _sounding = false;
        _midi = 0;
    }

    bool running() const { return _running; }
    // Running, and the first beat is still ahead.
    bool waiting(uint32_t nowMs) const { return _running && static_cast<int32_t>(nowMs - _startMs) < 0; }
    bool sounding() const { return _sounding; }
    uint8_t midi() const { return _midi; }
    // Counts the notes begun since start(): a new value means a new note even when the pitch repeats (a drum hit, a
    // plucked string restarting).
    uint32_t noteSerial() const { return _noteSerial; }
    // How long the current note sounds, in ms (its length less the closing gap).
    uint32_t noteSoundingMs() const { return _noteSoundingMs; }
    uint32_t tickMs() const { return _tickUs / 1000; }

    // The end of the voice, in ms after start (what JINGLE STATUS reports as the song's length).
    uint32_t lengthMs(const Score& score) const { return ticksToMs(score.totalTicks()); }

    // Advances to `nowMs`; true while the voice is still running (false after its last note).
    bool update(uint32_t nowMs) {
        if (!_running) {
            return false;
        }
        const int32_t elapsed = static_cast<int32_t>(nowMs - _startMs);
        if (elapsed < 0) {
            return true;  // before the first beat: silence
        }
        // A loop that stalled for several notes skips them: the song stays in time, it does not run behind.
        while (_index < _score->size() &&
               static_cast<uint32_t>(elapsed) >= ticksToMs(_noteStartTick + _score->at(_index).ticks)) {
            _noteStartTick += _score->at(_index).ticks;
            ++_index;
        }
        if (_index >= _score->size()) {
            stop();
            return false;
        }
        const Note& note = _score->at(_index);
        const uint32_t noteStartMs = ticksToMs(_noteStartTick);
        const uint32_t noteEndMs = ticksToMs(_noteStartTick + note.ticks);
        const uint32_t into = static_cast<uint32_t>(elapsed) - noteStartMs;
        if (_index != _lastIndex) {
            _lastIndex = _index;
            ++_noteSerial;
        }
        _midi = note.midi;
        _noteSoundingMs = soundingMs(noteEndMs - noteStartMs);
        _sounding = note.midi != 0 && into < _noteSoundingMs;
        return true;
    }

private:
    // Cumulative, from tick 0: no rounding error adds up over the song.
    uint32_t ticksToMs(uint32_t ticks) const {
        return static_cast<uint32_t>(static_cast<uint64_t>(ticks) * _tickUs / 1000u);
    }
    // A short silence closes each note so a repeated pitch is heard twice: a tenth of it, 10 to 40 ms, never more
    // than half the note.
    static uint32_t soundingMs(uint32_t noteMs) {
        uint32_t gap = noteMs / 10;
        gap = gap < 10 ? 10 : (gap > 40 ? 40 : gap);
        if (gap > noteMs / 2) {
            gap = noteMs / 2;
        }
        return noteMs - gap;
    }

    const Score* _score = nullptr;
    uint32_t _startMs = 0;
    uint32_t _tickUs = 0;
    size_t _index = 0;
    uint32_t _noteStartTick = 0;
    bool _running = false;
    bool _sounding = false;
    uint8_t _midi = 0;
    uint32_t _noteSerial = 0;
    uint32_t _noteSoundingMs = 0;
    size_t _lastIndex = static_cast<size_t>(-1);
};

}  // namespace jingle
