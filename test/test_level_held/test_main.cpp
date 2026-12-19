/*
LevelHeld on the host: the level held for a time is the highest 0.5 dB step reached for that long, counted over the
span; quiet input and long pauses do not count. Runs in native-test-behavior.
*/
#include <unity.h>

#include "../../src/detection/LevelHeld.h"

void setUp() {}
void tearDown() {}

namespace {
void feed(detection::LevelHeld& h, float level, uint32_t ms, uint32_t stepMs = 4) {
    for (uint32_t t = 0; t < ms; t += stepMs) {
        h.add(level, stepMs);
    }
}
}  // namespace

// A swelling call: 200 ms at 2000, then 40 ms at 4000. Held for 30 ms is the top, for 100 ms the body.
void test_held_is_the_level_reached_for_that_long() {
    detection::LevelHeld h;
    feed(h, 2000.0f, 200);
    feed(h, 4000.0f, 40);
    TEST_ASSERT_FLOAT_WITHIN(4000.0f * 0.06f, 4000.0f * 0.97f, h.held(30));
    TEST_ASSERT_FLOAT_WITHIN(2000.0f * 0.06f, 2000.0f * 0.97f, h.held(100));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, h.held(300));  // never that long
}

void test_quiet_and_pauses_do_not_count() {
    detection::LevelHeld h;
    feed(h, 100.0f, 500);  // under the floor
    TEST_ASSERT_EQUAL_FLOAT(0.0f, h.held(10));
    h.add(3000.0f, 1000);  // one value after a long pause counts as kMaxGapMs
    TEST_ASSERT_TRUE(h.held(detection::LevelHeld::kMaxGapMs) > 2800.0f);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, h.held(detection::LevelHeld::kMaxGapMs + 1));
    h.reset();
    TEST_ASSERT_EQUAL_FLOAT(0.0f, h.held(1));
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_held_is_the_level_reached_for_that_long);
    RUN_TEST(test_quiet_and_pauses_do_not_count);
    return UNITY_END();
}
