/*
Host test for the jingle mode's pure part (modes/jingle/Score.h): the voice text, the pitches, and the clock that
says which note sounds when. Runs in native-test-behavior.
*/
#include <unity.h>

#include <stdint.h>

#include "../../src/modes/jingle/Instruments.h"
#include "../../src/modes/jingle/Score.h"

void setUp() {}
void tearDown() {}

using jingle::Player;
using jingle::Score;

void test_pitches_are_equal_temperament() {
    uint8_t midi = 0;
    TEST_ASSERT_TRUE(jingle::parsePitch("c4", 2, midi));
    TEST_ASSERT_EQUAL_UINT8(60, midi);
    TEST_ASSERT_EQUAL_UINT32(262, jingle::midiToHz(60));
    TEST_ASSERT_TRUE(jingle::parsePitch("a4", 2, midi));
    TEST_ASSERT_EQUAL_UINT8(69, midi);
    TEST_ASSERT_EQUAL_UINT32(440, jingle::midiToHz(69));
    TEST_ASSERT_TRUE(jingle::parsePitch("f#3", 3, midi));
    TEST_ASSERT_EQUAL_UINT8(54, midi);
    TEST_ASSERT_TRUE(jingle::parsePitch("bb3", 3, midi));
    TEST_ASSERT_EQUAL_UINT8(58, midi);
    TEST_ASSERT_TRUE(jingle::parsePitch("Eb5", 3, midi));
    TEST_ASSERT_EQUAL_UINT8(75, midi);
    TEST_ASSERT_TRUE(jingle::parsePitch("r", 1, midi));
    TEST_ASSERT_EQUAL_UINT8(0, midi);
    TEST_ASSERT_EQUAL_UINT32(1047, jingle::midiToHz(84));  // c6
    TEST_ASSERT_EQUAL_UINT32(65, jingle::midiToHz(jingle::kMinMidi));  // c2
}

void test_pitches_outside_the_speaker_or_malformed_are_refused() {
    uint8_t midi = 0;
    TEST_ASSERT_FALSE(jingle::parsePitch("b1", 2, midi));   // below kMinMidi (c2)
    TEST_ASSERT_FALSE(jingle::parsePitch("c8", 2, midi));   // above kMaxMidi
    TEST_ASSERT_FALSE(jingle::parsePitch("h4", 2, midi));
    TEST_ASSERT_FALSE(jingle::parsePitch("x", 1, midi));  // ("c" alone is the crash cymbal)
    TEST_ASSERT_FALSE(jingle::parsePitch("c#", 2, midi));
    TEST_ASSERT_FALSE(jingle::parsePitch("c44", 3, midi));
    TEST_ASSERT_FALSE(jingle::parsePitch("rr", 2, midi));
}

void test_a_note_without_ticks_lasts_like_the_one_before() {
    Score s;
    TEST_ASSERT_TRUE(s.append("e5:4 e5 e5:8 r:4 g5"));
    TEST_ASSERT_EQUAL_size_t(5, s.size());
    TEST_ASSERT_EQUAL_UINT16(4, s.at(1).ticks);
    TEST_ASSERT_EQUAL_UINT16(8, s.at(2).ticks);
    TEST_ASSERT_EQUAL_UINT8(0, s.at(3).midi);
    TEST_ASSERT_EQUAL_UINT16(4, s.at(4).ticks);
    TEST_ASSERT_EQUAL_UINT32(24, s.totalTicks());
}

void test_the_default_ticks_at_the_start_is_a_quarter() {
    Score s;
    TEST_ASSERT_TRUE(s.append("c4 d4"));
    TEST_ASSERT_EQUAL_UINT32(8, s.totalTicks());
}

void test_parts_append_and_a_bad_part_changes_nothing() {
    Score s;
    TEST_ASSERT_TRUE(s.append("c4:4 d4"));
    const uint16_t crc = s.checksum();
    TEST_ASSERT_FALSE(s.append("e4:4 x9:4"));
    TEST_ASSERT_FALSE(s.append("e4:0"));
    TEST_ASSERT_FALSE(s.append("e4:"));
    TEST_ASSERT_FALSE(s.append("e4:1000"));
    TEST_ASSERT_EQUAL_size_t(2, s.size());
    TEST_ASSERT_EQUAL_UINT32(8, s.totalTicks());
    TEST_ASSERT_EQUAL_UINT16(crc, s.checksum());
    TEST_ASSERT_TRUE(s.append("  e4:8  "));  // extra spaces are fine
    TEST_ASSERT_EQUAL_size_t(3, s.size());
}

void test_a_bad_token_does_not_reset_the_remembered_ticks() {
    Score s;
    TEST_ASSERT_TRUE(s.append("c4:8"));
    TEST_ASSERT_FALSE(s.append("d4:2 zz"));
    TEST_ASSERT_TRUE(s.append("e4"));
    TEST_ASSERT_EQUAL_UINT16(8, s.at(1).ticks);
}

void test_a_full_score_refuses_more() {
    Score s;
    for (size_t i = 0; i < jingle::kMaxNotes; ++i) {
        TEST_ASSERT_TRUE(s.append("c4:1"));
    }
    TEST_ASSERT_FALSE(s.append("c4:1"));
    TEST_ASSERT_EQUAL_size_t(jingle::kMaxNotes, s.size());
}

void test_checksum_sees_pitch_and_length() {
    Score a, b, c;
    a.append("c4:4 d4:4");
    b.append("c4:4 d4:4");
    c.append("c4:4 d4:8");
    TEST_ASSERT_EQUAL_UINT16(a.checksum(), b.checksum());
    TEST_ASSERT_NOT_EQUAL(a.checksum(), c.checksum());
    Score d;
    d.append("c4:4 e4:4");
    TEST_ASSERT_NOT_EQUAL(a.checksum(), d.checksum());
}

// 100 ms ticks: a note of 4 ticks is 400 ms, 40 ms of it the closing gap.
void test_player_sounds_each_note_and_closes_it() {
    Score s;
    s.append("c4:4 r:2 e4:4");  // 0..400, 400..600 (rest), 600..1000
    Player p;
    p.start(s, 1000, 100000);
    TEST_ASSERT_TRUE(p.waiting(900));
    TEST_ASSERT_TRUE(p.update(900));
    TEST_ASSERT_FALSE(p.sounding());

    TEST_ASSERT_TRUE(p.update(1000));
    TEST_ASSERT_TRUE(p.sounding());
    TEST_ASSERT_EQUAL_UINT8(60, p.midi());
    TEST_ASSERT_TRUE(p.update(1359));
    TEST_ASSERT_TRUE(p.sounding());
    TEST_ASSERT_TRUE(p.update(1360));  // the gap
    TEST_ASSERT_FALSE(p.sounding());
    TEST_ASSERT_TRUE(p.update(1450));  // the rest
    TEST_ASSERT_FALSE(p.sounding());
    TEST_ASSERT_TRUE(p.update(1600));
    TEST_ASSERT_TRUE(p.sounding());
    TEST_ASSERT_EQUAL_UINT8(64, p.midi());
    TEST_ASSERT_FALSE(p.update(2000));  // the end
    TEST_ASSERT_FALSE(p.running());
    TEST_ASSERT_FALSE(p.sounding());
}

void test_player_skips_notes_a_stalled_loop_missed() {
    Score s;
    s.append("c4:4 d4:4 e4:4 f4:4");
    Player p;
    p.start(s, 0, 100000);
    TEST_ASSERT_TRUE(p.update(0));
    TEST_ASSERT_TRUE(p.update(1250));  // c4 0..400, d4 400..800, e4 800..1200, f4 1200..1600
    TEST_ASSERT_EQUAL_UINT8(65, p.midi());
    TEST_ASSERT_TRUE(p.sounding());
}

void test_two_players_with_different_voices_stay_in_step() {
    Score a, b;
    a.append("c4:3 d4:3 e4:2");
    b.append("g4:6 g4:2");
    TEST_ASSERT_EQUAL_UINT32(a.totalTicks(), b.totalTicks());
    Player pa, pb;
    // tick = 15,000,000 / 130 bpm = 115,384 us: not a whole millisecond; the cumulative maths must not drift.
    pa.start(a, 5000, 115384);
    pb.start(b, 5000, 115384);
    uint32_t endA = 0, endB = 0;
    for (uint32_t t = 5000; t < 6200; ++t) {
        if (!pa.update(t) && endA == 0) {
            endA = t;
        }
        if (!pb.update(t) && endB == 0) {
            endB = t;
        }
    }
    TEST_ASSERT_NOT_EQUAL(0, endA);
    TEST_ASSERT_EQUAL_UINT32(endA, endB);
}

void test_the_clock_survives_the_millisecond_wrap() {
    Score s;
    s.append("c4:4 d4:4");
    Player p;
    const uint32_t start = 0xFFFFFF00u;  // 256 ms before the wrap
    p.start(s, start, 100000);
    TEST_ASSERT_TRUE(p.update(start - 10));
    TEST_ASSERT_FALSE(p.sounding());
    TEST_ASSERT_TRUE(p.update(start + 10));
    TEST_ASSERT_TRUE(p.sounding());
    TEST_ASSERT_EQUAL_UINT8(60, p.midi());
    TEST_ASSERT_TRUE(p.update(start + 500));  // past the wrap
    TEST_ASSERT_EQUAL_UINT8(62, p.midi());
    TEST_ASSERT_TRUE(p.sounding());
}

void test_a_short_note_keeps_half_its_length() {
    Score s;
    s.append("c4:1");  // 20 ms at 20 ms per tick: a 10 ms gap would be half of it
    Player p;
    p.start(s, 0, 20000);
    TEST_ASSERT_TRUE(p.update(9));
    TEST_ASSERT_TRUE(p.sounding());
    TEST_ASSERT_TRUE(p.update(10));
    TEST_ASSERT_FALSE(p.sounding());
}

void test_an_empty_score_does_not_run() {
    Score s;
    Player p;
    p.start(s, 0, 100000);
    TEST_ASSERT_FALSE(p.running());
    TEST_ASSERT_FALSE(p.update(10));
}

void test_a_voice_survives_its_bytes() {
    Score a, b;
    a.append("c4:4 r:3 f#5:16 e7:1");
    uint8_t bytes[jingle::kMaxNotes * Score::kBytesPerNote];
    const size_t n = a.toBytes(bytes, sizeof(bytes));
    TEST_ASSERT_EQUAL_size_t(4 * Score::kBytesPerNote, n);
    TEST_ASSERT_TRUE(b.fromBytes(bytes, n));
    TEST_ASSERT_EQUAL_size_t(a.size(), b.size());
    TEST_ASSERT_EQUAL_UINT32(a.totalTicks(), b.totalTicks());
    TEST_ASSERT_EQUAL_UINT16(a.checksum(), b.checksum());
    TEST_ASSERT_EQUAL_size_t(0, a.toBytes(bytes, 3));  // too small
}

void test_damaged_stored_bytes_are_refused_whole() {
    Score s;
    s.append("c4");
    const uint8_t cutOff[] = {60, 4};                       // a note short of its last byte
    const uint8_t badPitch[] = {60, 4, 0, 200, 4, 0};      // 200 is no pitch
    const uint8_t zeroTicks[] = {60, 0, 0};
    const uint8_t tooLong[] = {60, 0x01, 0x02};             // 513 ticks
    TEST_ASSERT_FALSE(s.fromBytes(cutOff, sizeof(cutOff)));
    TEST_ASSERT_EQUAL_size_t(0, s.size());
    TEST_ASSERT_FALSE(s.fromBytes(badPitch, sizeof(badPitch)));
    TEST_ASSERT_EQUAL_size_t(0, s.size());
    TEST_ASSERT_FALSE(s.fromBytes(zeroTicks, sizeof(zeroTicks)));
    TEST_ASSERT_FALSE(s.fromBytes(tooLong, sizeof(tooLong)));
    TEST_ASSERT_EQUAL_UINT32(0, s.totalTicks());
}

void test_drum_hits_are_codes_below_every_pitch() {
    Score s;
    TEST_ASSERT_TRUE(s.append("k:4 h:2 h s:4 o c t r g2"));
    TEST_ASSERT_EQUAL_size_t(9, s.size());
    TEST_ASSERT_EQUAL_UINT8(jingle::kDrumKick, s.at(0).midi);
    TEST_ASSERT_EQUAL_UINT8(jingle::kDrumHat, s.at(1).midi);
    TEST_ASSERT_EQUAL_UINT16(2, s.at(2).ticks);
    TEST_ASSERT_EQUAL_UINT8(jingle::kDrumSnare, s.at(3).midi);
    TEST_ASSERT_EQUAL_UINT8(jingle::kDrumOpenHat, s.at(4).midi);
    TEST_ASSERT_EQUAL_UINT8(jingle::kDrumCrash, s.at(5).midi);
    TEST_ASSERT_EQUAL_UINT8(jingle::kDrumTom, s.at(6).midi);
    TEST_ASSERT_EQUAL_UINT8(0, s.at(7).midi);
    TEST_ASSERT_EQUAL_UINT8(43, s.at(8).midi);
    TEST_ASSERT_TRUE(jingle::isDrum(s.at(0).midi));
    TEST_ASSERT_FALSE(jingle::isDrum(0));
    TEST_ASSERT_FALSE(jingle::isDrum(jingle::kMinMidi));
    TEST_ASSERT_TRUE(jingle::kDrumCount <= jingle::kMinMidi);
    TEST_ASSERT_FALSE(s.append("x"));
}

void test_the_instrument_token_sets_the_voice_and_takes_no_time() {
    Score s;
    TEST_ASSERT_TRUE(s.append("@brass c4:4 e4"));
    TEST_ASSERT_EQUAL_UINT8(4, s.instrument());
    TEST_ASSERT_EQUAL_STRING("brass", jingle::instrumentName(s.instrument()));
    TEST_ASSERT_EQUAL_size_t(2, s.size());
    TEST_ASSERT_EQUAL_UINT32(8, s.totalTicks());
    TEST_ASSERT_FALSE(s.append("@trumpet c4"));  // unknown: the part is refused whole
    TEST_ASSERT_EQUAL_UINT8(4, s.instrument());
    TEST_ASSERT_EQUAL_size_t(2, s.size());
    s.clear();
    TEST_ASSERT_EQUAL_UINT8(0, s.instrument());
}

void test_a_sine_voice_keeps_its_checksum_and_an_instrument_changes_it() {
    Score plain;
    Score sine;
    Score brass;
    TEST_ASSERT_TRUE(plain.append("e5 e5 e5:8"));
    TEST_ASSERT_TRUE(sine.append("@sine e5 e5 e5:8"));
    TEST_ASSERT_TRUE(brass.append("@brass e5 e5 e5:8"));
    TEST_ASSERT_EQUAL_HEX16(0xB428, plain.checksum());  // what R12 reported for this voice on 2026-12-15
    TEST_ASSERT_EQUAL_HEX16(plain.checksum(), sine.checksum());
    TEST_ASSERT_NOT_EQUAL(plain.checksum(), brass.checksum());
}

void test_stored_bytes_keep_drum_hits() {
    Score s;
    TEST_ASSERT_TRUE(s.append("k:4 c2 s:2 r"));
    uint8_t bytes[32];
    const size_t n = s.toBytes(bytes, sizeof(bytes));
    Score back;
    TEST_ASSERT_TRUE(back.fromBytes(bytes, n));
    TEST_ASSERT_EQUAL_HEX16(s.checksum(), back.checksum());
    TEST_ASSERT_EQUAL_UINT8(jingle::kDrumKick, back.at(0).midi);
}

void test_the_player_counts_every_note_even_a_repeat() {
    Score s;
    TEST_ASSERT_TRUE(s.append("h:4 h h r"));
    Player p;
    p.start(s, 1000, 125000);  // 120 bpm: a tick 125 ms, a quarter 500 ms
    p.update(1000);
    TEST_ASSERT_EQUAL_UINT32(1, p.noteSerial());
    TEST_ASSERT_EQUAL_UINT32(460, p.noteSoundingMs());  // 500 less the 40 ms gap
    p.update(1200);
    TEST_ASSERT_EQUAL_UINT32(1, p.noteSerial());
    p.update(1500);
    TEST_ASSERT_EQUAL_UINT32(2, p.noteSerial());
    TEST_ASSERT_EQUAL_UINT8(jingle::kDrumHat, p.midi());
    p.update(2000);
    TEST_ASSERT_EQUAL_UINT32(3, p.noteSerial());
}

void test_overtones_stay_below_nyquist_and_never_peak_above_a_sine() {
    TEST_ASSERT_EQUAL_size_t(jingle::kMaxHarmonics, jingle::harmonicsBelowNyquist(65, 16000));
    TEST_ASSERT_EQUAL_size_t(3, jingle::harmonicsBelowNyquist(2000, 16000));  // 7200 / 2000
    TEST_ASSERT_EQUAL_size_t(1, jingle::harmonicsBelowNyquist(5000, 16000));
    for (uint8_t id = 0; id < jingle::kInstrumentCount; ++id) {
        const jingle::InstrumentShape& shape = jingle::instrumentShape(id);
        for (size_t used = 1; used <= jingle::kMaxHarmonics; ++used) {
            float sum = 0.0f;
            for (size_t k = 0; k < used; ++k) {
                sum += shape.harmonic[k];
            }
            if (sum > 0.0f) {
                TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, sum * jingle::harmonicNorm(shape, used));
            }
        }
    }
}

void test_envelopes_rise_and_plucked_notes_die_away() {
    const jingle::InstrumentShape& organ = jingle::instrumentShape(2);
    const jingle::InstrumentShape& pluck = jingle::instrumentShape(7);
    const jingle::InstrumentShape& string = jingle::instrumentShape(3);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, jingle::envelopeAt(organ, 2000));
    TEST_ASSERT_TRUE(jingle::envelopeAt(string, 10) < jingle::envelopeAt(string, 30));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, jingle::envelopeAt(pluck, pluck.attackMs));
    TEST_ASSERT_TRUE(jingle::envelopeAt(pluck, 2000) < 0.01f);
}

void test_drum_clips_are_bounded_and_not_silent() {
    static int16_t buf[16000];
    for (uint8_t code = jingle::kDrumKick; code < jingle::kDrumCount; ++code) {
        const size_t n = jingle::renderDrum(code, buf, 16000, 16000);
        TEST_ASSERT_EQUAL_size_t(jingle::drumLengthMs(code) * 16, n);
        int32_t peak = 0;
        for (size_t i = 0; i < n; ++i) {
            const int32_t a = buf[i] < 0 ? -buf[i] : buf[i];
            peak = a > peak ? a : peak;
        }
        TEST_ASSERT_TRUE(peak > 3000);
        TEST_ASSERT_TRUE(peak <= 32200);
    }
    TEST_ASSERT_EQUAL_size_t(10, jingle::renderDrum(jingle::kDrumCrash, buf, 10, 16000));  // capped by the buffer
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_pitches_are_equal_temperament);
    RUN_TEST(test_pitches_outside_the_speaker_or_malformed_are_refused);
    RUN_TEST(test_a_note_without_ticks_lasts_like_the_one_before);
    RUN_TEST(test_the_default_ticks_at_the_start_is_a_quarter);
    RUN_TEST(test_parts_append_and_a_bad_part_changes_nothing);
    RUN_TEST(test_a_bad_token_does_not_reset_the_remembered_ticks);
    RUN_TEST(test_a_full_score_refuses_more);
    RUN_TEST(test_checksum_sees_pitch_and_length);
    RUN_TEST(test_player_sounds_each_note_and_closes_it);
    RUN_TEST(test_player_skips_notes_a_stalled_loop_missed);
    RUN_TEST(test_two_players_with_different_voices_stay_in_step);
    RUN_TEST(test_the_clock_survives_the_millisecond_wrap);
    RUN_TEST(test_a_short_note_keeps_half_its_length);
    RUN_TEST(test_an_empty_score_does_not_run);
    RUN_TEST(test_a_voice_survives_its_bytes);
    RUN_TEST(test_damaged_stored_bytes_are_refused_whole);
    RUN_TEST(test_drum_hits_are_codes_below_every_pitch);
    RUN_TEST(test_the_instrument_token_sets_the_voice_and_takes_no_time);
    RUN_TEST(test_a_sine_voice_keeps_its_checksum_and_an_instrument_changes_it);
    RUN_TEST(test_stored_bytes_keep_drum_hits);
    RUN_TEST(test_the_player_counts_every_note_even_a_repeat);
    RUN_TEST(test_overtones_stay_below_nyquist_and_never_peak_above_a_sine);
    RUN_TEST(test_envelopes_rise_and_plucked_notes_die_away);
    RUN_TEST(test_drum_clips_are_bounded_and_not_silent);
    return UNITY_END();
}
