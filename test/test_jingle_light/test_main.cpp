/*
Host test for the jingle mode's light (modes/jingle/JingleLight.h): a colour per pitch class, a pulse per note, a
dim rest and the idle glow. Runs in native-test-behavior.
*/
#include <unity.h>

#include "../../src/modes/jingle/JingleLight.h"

void setUp() {}
void tearDown() {}

using jingle::lightFrame;

void test_idle_is_the_warm_glow() {
    const jingle::LightHsb f = lightFrame(false, false, 0, 0);
    TEST_ASSERT_EQUAL_FLOAT(jingle::light::kIdleHue, f.hueDeg);
    TEST_ASSERT_EQUAL_FLOAT(jingle::light::kIdleBright, f.bright);
}

void test_each_pitch_class_has_its_hue_in_every_octave() {
    TEST_ASSERT_EQUAL_FLOAT(0.0f, jingle::hueOfMidi(60));    // c4 red
    TEST_ASSERT_EQUAL_FLOAT(0.0f, jingle::hueOfMidi(72));    // c5 the same
    TEST_ASSERT_EQUAL_FLOAT(210.0f, jingle::hueOfMidi(67));  // g4
    TEST_ASSERT_EQUAL_FLOAT(330.0f, jingle::hueOfMidi(71));  // b4
}

void test_a_note_flashes_then_settles() {
    const float at0 = lightFrame(true, true, 64, 0).bright;
    const float at100 = lightFrame(true, true, 64, 100).bright;
    const float at2000 = lightFrame(true, true, 64, 2000).bright;
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, at0);
    TEST_ASSERT_TRUE(at100 < at0 && at100 > at2000);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, jingle::light::kHoldBright, at2000);
}

void test_a_rest_or_a_note_gap_is_dark_next_to_a_note() {
    const jingle::LightHsb rest = lightFrame(true, false, 0, 0);
    TEST_ASSERT_EQUAL_FLOAT(jingle::light::kRestBright, rest.bright);
    TEST_ASSERT_TRUE(rest.bright < lightFrame(false, false, 0, 0).bright);
    TEST_ASSERT_TRUE(rest.bright < jingle::light::kHoldBright);
}

void test_the_colour_follows_the_pitch() {
    TEST_ASSERT_EQUAL_FLOAT(120.0f, lightFrame(true, true, 64, 0).hueDeg);  // e
    TEST_ASSERT_EQUAL_FLOAT(150.0f, lightFrame(true, true, 65, 0).hueDeg);  // f
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_idle_is_the_warm_glow);
    RUN_TEST(test_each_pitch_class_has_its_hue_in_every_octave);
    RUN_TEST(test_a_note_flashes_then_settles);
    RUN_TEST(test_a_rest_or_a_note_gap_is_dark_next_to_a_note);
    RUN_TEST(test_the_colour_follows_the_pitch);
    return UNITY_END();
}
