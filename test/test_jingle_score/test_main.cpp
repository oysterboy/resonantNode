/*
Host test for the jingle mode's pure part (modes/jingle/Score.h): the voice text, the pitches, and the clock that
says which note sounds when. Runs in native-test-behavior.
*/
#include <unity.h>

#include <stdint.h>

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
    TEST_ASSERT_EQUAL_UINT32(104, jingle::midiToHz(jingle::kMinMidi));
}

void test_pitches_outside_the_speaker_or_malformed_are_refused() {
    uint8_t midi = 0;
    TEST_ASSERT_FALSE(jingle::parsePitch("c2", 2, midi));   // 65 Hz: below what the amp renders
    TEST_ASSERT_FALSE(jingle::parsePitch("c8", 2, midi));   // above kMaxMidi
    TEST_ASSERT_FALSE(jingle::parsePitch("h4", 2, midi));
    TEST_ASSERT_FALSE(jingle::parsePitch("c", 1, midi));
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
    return UNITY_END();
}
