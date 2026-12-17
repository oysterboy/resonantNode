/*
Room capture on the host: the level trace's windows (a sine at the tone reads its amplitude on both fields, off
the tone only broadband), the ring and hold order, the clip's mu-law and its base64 read-back. Runs in
native-test-behavior.
*/
#include <unity.h>

#include <math.h>

#include <string>

#include "../../src/audio/RoomCapture.h"

using room_capture::ClipRecorder;
using room_capture::LevelTrace;

void setUp() {}
void tearDown() {}

namespace {
void feedSine(LevelTrace& t, float hz, float amplitude, int samples, int rate, int& phase) {
    for (int i = 0; i < samples; ++i, ++phase) {
        t.push(static_cast<int32_t>(amplitude * sinf(2.0f * 3.14159265f * hz * phase / rate)));
    }
}
}  // namespace

void test_halfdb_scale() {
    TEST_ASSERT_EQUAL_UINT8(0, room_capture::halfDb(0.0f));
    TEST_ASSERT_EQUAL_UINT8(0, room_capture::halfDb(1.0f));
    TEST_ASSERT_EQUAL_UINT8(80, room_capture::halfDb(100.0f));  // 40 dB
    TEST_ASSERT_EQUAL_UINT8(255, room_capture::halfDb(1.0e8f));
}

void test_a_sine_at_the_tone_reads_its_amplitude_on_both_fields() {
    uint8_t ring[2 * 16], held[2 * 16];
    LevelTrace t;
    t.begin(ring, held, 16, 16000, 8, 3000.0f);
    int phase = 0;
    feedSine(t, 3000.0f, 10000.0f, 128 * 4, 16000, phase);
    TEST_ASSERT_EQUAL_UINT32(4, t.hold(0));
    const uint8_t expect = room_capture::halfDb(10000.0f);  // 160
    for (size_t i = 0; i < 4; ++i) {
        TEST_ASSERT_UINT8_WITHIN(2, expect, t.held(i, 0));
        TEST_ASSERT_UINT8_WITHIN(2, expect, t.held(i, 1));
    }
}

void test_off_the_tone_only_broadband_reads_it() {
    uint8_t ring[2 * 16], held[2 * 16];
    LevelTrace t;
    t.begin(ring, held, 16, 16000, 8, 3000.0f);
    int phase = 0;
    feedSine(t, 2000.0f, 10000.0f, 128 * 2, 16000, phase);
    t.hold(0);
    TEST_ASSERT_UINT8_WITHIN(2, room_capture::halfDb(10000.0f), t.held(1, 0));
    TEST_ASSERT_TRUE(t.held(1, 1) + 40 < t.held(1, 0));  // > 20 dB down
}

void test_the_ring_keeps_the_last_windows_oldest_first() {
    uint8_t ring[2 * 4], held[2 * 4];
    LevelTrace t;
    t.begin(ring, held, 4, 16000, 8, 1000.0f);
    int phase = 0;
    const float amps[6] = {100.0f, 200.0f, 400.0f, 800.0f, 1600.0f, 3200.0f};
    for (float a : amps) {
        feedSine(t, 1000.0f, a, 128, 16000, phase);
    }
    TEST_ASSERT_EQUAL_UINT32(4, t.hold(0));
    for (size_t i = 0; i < 4; ++i) {
        TEST_ASSERT_UINT8_WITHIN(2, room_capture::halfDb(amps[i + 2]), t.held(i, 0));
    }
    TEST_ASSERT_EQUAL_UINT32(2, t.hold(2));
    TEST_ASSERT_UINT8_WITHIN(2, room_capture::halfDb(3200.0f), t.held(1, 0));
}

void test_mulaw_known_values() {
    TEST_ASSERT_EQUAL_HEX8(0xFF, room_capture::muLaw(0));
    TEST_ASSERT_EQUAL_HEX8(0x80, room_capture::muLaw(32767));
    TEST_ASSERT_EQUAL_HEX8(0x00, room_capture::muLaw(-32768));
}

void test_base64() {
    char out[16];
    const uint8_t a[] = {'M', 'a', 'n'};
    room_capture::base64(a, 3, out);
    TEST_ASSERT_EQUAL_STRING("TWFu", out);
    room_capture::base64(a, 2, out);
    TEST_ASSERT_EQUAL_STRING("TWE=", out);
    room_capture::base64(a, 1, out);
    TEST_ASSERT_EQUAL_STRING("TQ==", out);
}

void test_the_clip_records_n_samples_then_stops_and_reads_back() {
    uint8_t store[5];
    ClipRecorder c;
    c.begin(store, 5);
    for (int i = 0; i < 8; ++i) {
        c.push(0);
    }
    TEST_ASSERT_FALSE(c.recording());
    TEST_ASSERT_EQUAL_UINT32(5, c.length());
    char out[16];
    TEST_ASSERT_EQUAL_UINT32(3, c.read(2, 10, out));
    TEST_ASSERT_EQUAL_STRING("////", out);  // three 0xFF
    TEST_ASSERT_EQUAL_UINT32(0, c.read(5, 3, out));
}

void test_the_clip_peak_is_on_the_16_bit_scale() {
    uint8_t store[3];
    ClipRecorder c;
    c.begin(store, 3);
    c.push(-1000 * 256);
    c.push(40000 * 256);  // clamps
    TEST_ASSERT_EQUAL_INT32(32767, c.peak());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_halfdb_scale);
    RUN_TEST(test_a_sine_at_the_tone_reads_its_amplitude_on_both_fields);
    RUN_TEST(test_off_the_tone_only_broadband_reads_it);
    RUN_TEST(test_the_ring_keeps_the_last_windows_oldest_first);
    RUN_TEST(test_mulaw_known_values);
    RUN_TEST(test_base64);
    RUN_TEST(test_the_clip_records_n_samples_then_stops_and_reads_back);
    RUN_TEST(test_the_clip_peak_is_on_the_16_bit_scale);
    return UNITY_END();
}
