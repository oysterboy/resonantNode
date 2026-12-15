/*
Host test for the jingle mode's light (modes/jingle/JingleLight.h): a colour per register, a flash in each drum's own colour,
a slow fall to the hold level for a long note, a dim rest and the idle glow, and the settings JINGLE LIGHT changes.
Runs in native-test-behavior.
*/
#include <unity.h>

#include "../../src/modes/jingle/JingleLight.h"

void setUp() {}
void tearDown() {}

using jingle::lightFrame;
using jingle::LightSettings;

void test_idle_is_the_warm_glow() {
    const jingle::LightHsb f = lightFrame(false, false, 0, 0);
    TEST_ASSERT_EQUAL_FLOAT(jingle::light::kIdleHue, f.hueDeg);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, LightSettings().idlePct / 100.0f, f.bright);
}

void test_the_colour_rises_with_the_register() {
    TEST_ASSERT_EQUAL_FLOAT(0.0f, lightFrame(true, true, 40, 0).hueDeg);   // bass: red
    TEST_ASSERT_EQUAL_FLOAT(0.0f, lightFrame(true, true, 48, 0).hueDeg);
    TEST_ASSERT_EQUAL_FLOAT(120.0f, lightFrame(true, true, 66, 0).hueDeg);  // the middle: green
    TEST_ASSERT_EQUAL_FLOAT(240.0f, lightFrame(true, true, 84, 0).hueDeg);  // the top of the tune: blue
    TEST_ASSERT_TRUE(lightFrame(true, true, 60, 0).hueDeg < lightFrame(true, true, 72, 0).hueDeg);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, lightFrame(true, true, 84, 0).sat);
    TEST_ASSERT_TRUE(lightFrame(true, true, 90, 0).sat < 1.0f);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, lightFrame(true, true, 96, 0).sat);  // white above
}

void test_a_drum_hit_is_a_short_flash_in_its_own_colour() {
    const jingle::LightHsb hit = lightFrame(true, true, jingle::kDrumSnare, 0);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, hit.bright);
    TEST_ASSERT_TRUE(lightFrame(true, true, jingle::kDrumSnare, 300).bright < 0.05f);
    // every drum its own colour; the crash is white and rings longest
    for (uint8_t a = jingle::kDrumKick; a < jingle::kDrumCount; ++a) {
        for (uint8_t b = a + 1; b < jingle::kDrumCount; ++b) {
            const jingle::LightHsb x = lightFrame(true, true, a, 0), y = lightFrame(true, true, b, 0);
            TEST_ASSERT_TRUE(x.hueDeg != y.hueDeg || x.sat != y.sat);
        }
    }
    TEST_ASSERT_EQUAL_FLOAT(0.0f, lightFrame(true, true, jingle::kDrumCrash, 0).sat);
    TEST_ASSERT_TRUE(lightFrame(true, true, jingle::kDrumCrash, 300).bright >
                     lightFrame(true, true, jingle::kDrumHat, 300).bright);
}

void test_a_long_note_stays_lit_and_a_short_hold_can_be_set() {
    const float at0 = lightFrame(true, true, 64, 0).bright;
    const float at1000 = lightFrame(true, true, 64, 1000).bright;
    const float at8000 = lightFrame(true, true, 64, 8000).bright;
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, at0);
    TEST_ASSERT_TRUE(at1000 > 0.7f);  // a second into a long note it is still clearly bright
    TEST_ASSERT_FLOAT_WITHIN(0.01f, LightSettings().holdPct / 100.0f, at8000);
    LightSettings quick;
    quick.holdPct = 20;
    quick.decayMs = 100;
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.2f, lightFrame(true, true, 64, 2000, quick).bright);
}

void test_a_rest_or_a_note_gap_is_dark_next_to_a_note() {
    const jingle::LightHsb rest = lightFrame(true, false, 0, 0);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, LightSettings().restPct / 100.0f, rest.bright);
    TEST_ASSERT_TRUE(rest.bright < lightFrame(false, false, 0, 0).bright);
    TEST_ASSERT_TRUE(rest.bright < LightSettings().holdPct / 100.0f);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_idle_is_the_warm_glow);
    RUN_TEST(test_the_colour_rises_with_the_register);
    RUN_TEST(test_a_drum_hit_is_a_short_flash_in_its_own_colour);
    RUN_TEST(test_a_long_note_stays_lit_and_a_short_hold_can_be_set);
    RUN_TEST(test_a_rest_or_a_note_gap_is_dark_next_to_a_note);
    return UNITY_END();
}
