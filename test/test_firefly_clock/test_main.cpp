/*
The firefly clock on the host (BEH-013, decisions/2026-12-19-firefly-a-behavior-in-the-node.md): FireflyClock's rules
against the desk model's (tools/sim/firefly.py, Node.pulse / step_excited / wake), and ResonantBehavior picking the
rule set by behavior.firefly (0 = the answer automaton, untouched by the clock's params). Runs in
native-test-behavior.
*/
#include <unity.h>

#include <initializer_list>

#include "../../src/behavior/BehaviorProfile.h"
#include "../../src/behavior/FireflyClock.h"
#include "../../src/behavior/ResonantBehavior.h"
#include "../../src/detection/evaluation/OccurrenceVerdict.h"

#include "../../src/behavior/ResonantBehavior.cpp"

namespace {

using Decision = ResonantBehavior::BehaviorDecision;

uint32_t gScript[16];
size_t gScriptLen = 0;
size_t gScriptAt = 0;
uint32_t scripted(uint32_t bound) {
    const uint32_t v = gScriptAt < gScriptLen ? gScript[gScriptAt++] : 0U;
    return bound == 0 ? 0U : v % bound;
}
void script(std::initializer_list<uint32_t> values) {
    gScriptLen = 0;
    gScriptAt = 0;
    for (uint32_t v : values) {
        gScript[gScriptLen++] = v;
    }
}

// Period 2 s, no spread, eps 0.15, refractory 500 ms; K and the dark as given (K 0: always awake).
FireflyClock makeClock(uint32_t awakePeriods = 0, uint32_t darkMs = 15000, uint32_t wake = FireflyClock::kWakeJoin) {
    FireflyClock c;
    FireflyClock::Config cfg;
    cfg.periodMs = 2000;
    cfg.spreadPct = 0;
    cfg.couplingPct = 15;
    cfg.awakePeriods = awakePeriods;
    cfg.darkMs = darkMs;
    cfg.wake = wake;
    cfg.refractoryMs = 500;
    c.configure(cfg);
    c.setRandomSource(&scripted);
    c.setPeriodOffsetPermille(0);
    return c;
}

// The first ms in [from, to] at which update() asks for a call; 0 when none.
unsigned long firstCall(FireflyClock& c, unsigned long from, unsigned long to) {
    for (unsigned long t = from; t <= to; ++t) {
        if (c.update(t).call) {
            return t;
        }
    }
    return 0;
}

detection::OccurrenceVerdict train(unsigned long startMs, unsigned long heardAtMs) {
    detection::OccurrenceVerdict v;
    v.type = detection::VerdictType::SinglePulse;
    v.accepted = true;
    v.proposalMatched = true;
    v.supportMatched = true;
    v.valid = true;
    v.primaryStartMs = startMs;
    v.primaryHeardAtMs = heardAtMs;
    v.primaryAcceptedMs = heardAtMs;
    v.primaryDurationMs = heardAtMs - startMs;
    v.primaryStrength = 9000.0f;
    return v;
}

}  // namespace

void setUp() {
    script({});
}
void tearDown() {}

// Free run: a call each own period; the spread scales the period by the node's offset.
void test_free_run_calls_every_period() {
    FireflyClock c = makeClock();
    c.startWithCall(0);
    TEST_ASSERT_EQUAL_UINT32(2000, firstCall(c, 1, 2500));
    TEST_ASSERT_EQUAL_UINT32(4000, firstCall(c, 2001, 4500));
    TEST_ASSERT_EQUAL_UINT32(2, c.counters().calls - c.counters().starts);

    FireflyClock::Config cfg = c.config();
    cfg.spreadPct = 2;
    c.configure(cfg);
    c.setPeriodOffsetPermille(1000);
    TEST_ASSERT_EQUAL_FLOAT(2040.0f, c.periodMs());
    c.setPeriodOffsetPermille(-500);
    TEST_ASSERT_EQUAL_FLOAT(1980.0f, c.periodMs());
}

// Without a set offset, the first start draws it from the random source, once: 2000 of 2001 -> +1, the top.
void test_offset_drawn_once_from_the_random_source() {
    FireflyClock c;
    FireflyClock::Config cfg;
    cfg.awakePeriods = 0;
    c.configure(cfg);  // spread 2 %
    c.setRandomSource(&scripted);
    script({2000, 0});
    c.startWithCall(0);
    TEST_ASSERT_EQUAL_INT32(1000, c.periodOffsetPermille());
    TEST_ASSERT_EQUAL_FLOAT(2040.0f, c.periodMs());
    c.reset();
    c.startWithCall(10000);  // a reset keeps the node's tempo
    TEST_ASSERT_EQUAL_INT32(1000, c.periodOffsetPermille());
}

// A train in the refractory after the own call does nothing; a later one advances the phase on the concave curve:
// phi 0.5 -> f^-1(f(0.5) + 0.15) = 0.814.
void test_advance_late_none_in_refractory() {
    FireflyClock c = makeClock();
    c.startWithCall(0);
    TEST_ASSERT_TRUE(FireflyClock::Heard::Refractory == c.heard(300, 300));  // 300 ms < 500
    TEST_ASSERT_EQUAL_UINT32(150, c.phasePermille(300));
    TEST_ASSERT_EQUAL_UINT32(1, c.counters().refractory);

    TEST_ASSERT_TRUE(FireflyClock::Heard::Advanced == c.heard(1000, 1000));
    TEST_ASSERT_UINT32_WITHIN(2, 814, c.phasePermille(1000));
    // The call comes earlier by the advance: (1 - 0.814) x 2 s after the train.
    TEST_ASSERT_UINT32_WITHIN(5, 1000 + 372, firstCall(c, 1001, 2500));
}

// The pulse acts on the phase the node had when the heard train started (the verdict's primaryStartMs), then moves
// forward by the lag: heard at 1300, started at 1000 -> acts on phi 0.5, lands at 0.814 + 0.15.
void test_back_dating_from_the_train_start() {
    FireflyClock c = makeClock();
    c.startWithCall(0);
    TEST_ASSERT_TRUE(FireflyClock::Heard::Advanced == c.heard(1300, 1000));
    TEST_ASSERT_UINT32_WITHIN(2, 964, c.phasePermille(1300));
    // A start inside the refractory is refractory, though the verdict comes after it.
    FireflyClock d = makeClock();
    d.startWithCall(0);
    TEST_ASSERT_TRUE(FireflyClock::Heard::Refractory == d.heard(700, 400));
}

// Absorption: a charge at or past 1 takes the heard train's start as the own beat, no call now; the next call lands a
// period after the heard train.
void test_absorption_aligns_to_the_heard_beat() {
    FireflyClock c = makeClock();
    c.startWithCall(0);
    TEST_ASSERT_TRUE(FireflyClock::Heard::Aligned == c.heard(1900, 1800));  // acts on phi 0.9
    TEST_ASSERT_EQUAL_UINT32(50, c.phasePermille(1900));
    TEST_ASSERT_EQUAL_UINT32(3800, firstCall(c, 1900, 4000));
    TEST_ASSERT_EQUAL_UINT32(1, c.counters().aligned);
}

// A train that started before the own last call (heard after it) wraps: it aligns the clock to its beat without a
// second call.
void test_train_before_the_own_call_wraps_without_a_double_call() {
    FireflyClock c = makeClock();
    c.startWithCall(0);
    TEST_ASSERT_EQUAL_UINT32(2000, firstCall(c, 1, 2100));
    TEST_ASSERT_TRUE(FireflyClock::Heard::Aligned == c.heard(2050, 1900));
    TEST_ASSERT_EQUAL_UINT32(75, c.phasePermille(2050));
    TEST_ASSERT_EQUAL_UINT32(3900, firstCall(c, 2051, 4000));
}

// The excited clock: awake K periods past the start; own calls do not extend it, a heard train does; at the lapse
// dark for D (heard trains ignored), then asleep.
void test_excited_lapse_dark_then_asleep() {
    FireflyClock c = makeClock(3, 15000);
    c.startWithCall(0);
    TEST_ASSERT_EQUAL_UINT32(2000, firstCall(c, 1, 2100));
    TEST_ASSERT_EQUAL_UINT32(4000, firstCall(c, 2001, 4100));
    FireflyClock::Tick t = c.update(6000);  // the stop comes before the call due at the same ms
    TEST_ASSERT_TRUE(t.lapsed);
    TEST_ASSERT_FALSE(t.call);
    TEST_ASSERT_TRUE(FireflyClock::Mode::Dark == c.mode(6000));
    TEST_ASSERT_EQUAL_UINT32(15000, c.darkRemainingMs(6000));

    TEST_ASSERT_TRUE(FireflyClock::Heard::Dark == c.heard(10000, 9800));
    TEST_ASSERT_TRUE(FireflyClock::Mode::Dark == c.mode(10000));
    TEST_ASSERT_EQUAL_UINT32(1, c.counters().dark);
    TEST_ASSERT_TRUE(FireflyClock::Mode::Asleep == c.mode(21000));
    TEST_ASSERT_EQUAL_UINT32(0, firstCall(c, 6001, 30000));  // asleep: no calls
    TEST_ASSERT_EQUAL_UINT32(1, c.counters().lapses);

    // A heard train keeps it awake K periods past itself.
    FireflyClock d = makeClock(3, 15000);
    d.startWithCall(0);
    d.heard(5000, 5000);
    TEST_ASSERT_TRUE(FireflyClock::Mode::Awake == d.mode(10999));
    TEST_ASSERT_EQUAL_UINT32(6000, d.awakeRemainingMs(5000));
    TEST_ASSERT_TRUE(FireflyClock::Mode::Dark == d.mode(11000));
}

// A lapse noticed late (no update in between) still counts the dark from the stop.
void test_dark_counts_from_the_stop() {
    FireflyClock c = makeClock(3, 15000);
    c.startWithCall(0);
    TEST_ASSERT_TRUE(FireflyClock::Heard::Dark == c.heard(20000, 19900));
    TEST_ASSERT_TRUE(FireflyClock::Heard::Woken == c.heard(21000, 20900));
}

// Woken while asleep: join the heard beat (phase = lag / T, the next call a period after the heard one), or a random
// phase.
void test_wake_join_and_random() {
    FireflyClock c = makeClock(3, 15000, FireflyClock::kWakeJoin);
    TEST_ASSERT_TRUE(FireflyClock::Mode::Asleep == c.mode(0));
    TEST_ASSERT_TRUE(FireflyClock::Heard::Woken == c.heard(1000, 800));
    TEST_ASSERT_EQUAL_UINT32(100, c.phasePermille(1000));
    TEST_ASSERT_EQUAL_UINT32(2800, firstCall(c, 1001, 3000));
    TEST_ASSERT_EQUAL_UINT32(1, c.counters().woken);
    TEST_ASSERT_EQUAL_UINT32(0, c.counters().pulses);  // the wake itself is no pulse

    FireflyClock r = makeClock(3, 15000, FireflyClock::kWakeRandom);
    script({250});
    TEST_ASSERT_TRUE(FireflyClock::Heard::Woken == r.heard(1000, 800));
    TEST_ASSERT_EQUAL_UINT32(250, r.phasePermille(1000));
    TEST_ASSERT_EQUAL_UINT32(2500, firstCall(r, 1001, 3000));
}

// K 0: always awake, never dark.
void test_k_zero_never_sleeps() {
    FireflyClock c = makeClock(0, 15000);
    c.startWithCall(0);
    TEST_ASSERT_TRUE(FireflyClock::Mode::Awake == c.mode(600000));
    TEST_ASSERT_EQUAL_UINT32(0, c.counters().lapses);
}

// --- ResonantBehavior ---

namespace {

BehaviorGateConfig fireflyConfig() {
    BehaviorGateConfig cfg;
    cfg.firefly = true;
    cfg.fireflySpreadPct = 0;
    cfg.idleTimeoutMs = 1000;
    cfg.idleTimeVariationMs = 0;
    cfg.refractoryAfterEmitMs = 200;
    return cfg;
}

ResonantBehavior makeBehavior(const BehaviorGateConfig& cfg) {
    ResonantBehavior b;
    b.configure(cfg);
    b.resetState();
    b.setRandomSource(&scripted);
    return b;
}

// Play what Behavior asked for: started at now, 165 ms long, then the refractory passes.
void play(ResonantBehavior& b, unsigned long now) {
    b.notifyChirpStarted(now, 165);
    b.notifyChirpFinished(now + 165);
    b.update(now + 165 + 200);
}

}  // namespace

// behavior.firefly is off by default; off, the clock's params change nothing: the same verdicts, the same answers.
void test_firefly_off_is_the_answer_automaton() {
    BehaviorGateConfig plain;
    plain.idleEnabled = false;
    plain.levelMax = 0;
    plain.refractoryAfterEmitMs = 200;  // over before the next train (play() waits 200 ms past the call)
    TEST_ASSERT_FALSE(plain.firefly);
    BehaviorGateConfig tuned = plain;
    tuned.fireflyPeriodMs = 900;
    tuned.fireflyCouplingPct = 80;
    tuned.fireflyAwakePeriods = 0;
    tuned.fireflyWake = 1;
    ResonantBehavior a = makeBehavior(plain);
    ResonantBehavior b = makeBehavior(tuned);
    for (unsigned long t = 1000; t <= 9000; t += 4000) {
        TEST_ASSERT_TRUE(Decision::ConsumedPattern == a.handleOccurrenceVerdict(train(t - 165, t), t));
        TEST_ASSERT_TRUE(Decision::ConsumedPattern == b.handleOccurrenceVerdict(train(t - 165, t), t));
        a.update(t + 100);
        b.update(t + 100);
        TEST_ASSERT_TRUE(a.shouldStartChirp());
        TEST_ASSERT_TRUE(b.shouldStartChirp());
        TEST_ASSERT_EQUAL_STRING("heard_pattern", b.chirpRequestSourceName());
        play(a, t + 100);
        play(b, t + 100);
    }
    TEST_ASSERT_EQUAL_UINT32(a.emittedCount(), b.emittedCount());
    TEST_ASSERT_EQUAL_STRING("asleep", b.status(9000).fireflyMode);
    TEST_ASSERT_EQUAL_UINT32(0, b.status(9000).fireflyCalls);
}

// On: the idle call starts the clock, the clock then calls a period after it with the network signal; a heard train
// wakes or moves the clock and is never answered; no level, no rest.
void test_firefly_on_calls_from_the_clock() {
    ResonantBehavior b = makeBehavior(fireflyConfig());
    b.update(0);  // schedules the idle call at 1000
    b.update(999);
    TEST_ASSERT_FALSE(b.shouldStartChirp());
    b.update(1000);
    TEST_ASSERT_TRUE(b.shouldStartChirp());
    TEST_ASSERT_EQUAL_STRING("idle", b.chirpRequestSourceName());
    TEST_ASSERT_EQUAL_STRING("awake", b.status(1000).fireflyMode);
    play(b, 1000);
    for (unsigned long t = 1366; t < 3000; t += 50) {
        b.update(t);
        TEST_ASSERT_FALSE(b.shouldStartChirp());
    }
    b.update(3000);
    TEST_ASSERT_TRUE(b.shouldStartChirp());
    TEST_ASSERT_EQUAL_STRING("firefly", b.chirpRequestSourceName());
    TEST_ASSERT_TRUE(b.chirpRequestSource() == ResonantBehavior::ChirpRequestSource::Firefly);
    TEST_ASSERT_TRUE(ResonantBehavior::SignalShape::NetworkSignal == b.signalShape());
    play(b, 3000);
    TEST_ASSERT_EQUAL_UINT32(0, b.level(3500));
    TEST_ASSERT_EQUAL_UINT32(0, b.restsEntered());

    // A train late in the cycle advances the clock: the next call comes before 5000.
    TEST_ASSERT_TRUE(Decision::ClockAdvanced == b.handleOccurrenceVerdict(train(4000, 4165), 4165));
    unsigned long called = 0;
    for (unsigned long t = 4166; t <= 5000 && called == 0; ++t) {
        b.update(t);
        if (b.shouldStartChirp()) {
            called = t;
        }
    }
    TEST_ASSERT_TRUE(called > 4166 && called < 5000);
    TEST_ASSERT_EQUAL_UINT32(1, b.status(called).fireflyPulses);
}

// Asleep, a heard train wakes the clock (join: the next call a period after the heard train's start), with no
// answer scheduled; the own call's refractory is the call's length plus the after-own refractory.
void test_firefly_heard_train_wakes_and_is_not_answered() {
    BehaviorGateConfig cfg = fireflyConfig();
    cfg.idleEnabled = false;
    ResonantBehavior b = makeBehavior(cfg);
    TEST_ASSERT_TRUE(Decision::ClockWoken == b.handleOccurrenceVerdict(train(1000, 1165), 1165));
    TEST_ASSERT_EQUAL_STRING("clock_woken", b.lastDecisionName());
    TEST_ASSERT_TRUE(b.state() == ResonantBehavior::State::Idle);
    unsigned long called = 0;
    for (unsigned long t = 1166; t <= 3500 && called == 0; ++t) {
        b.update(t);
        if (b.shouldStartChirp()) {
            called = t;
        }
    }
    TEST_ASSERT_EQUAL_UINT32(3000, called);
    play(b, 3000);
    // 300 ms after the own call's start: inside 165 + 200.
    TEST_ASSERT_TRUE(Decision::RefractoryAfterEmit == b.handleOccurrenceVerdict(train(3300, 3465), 3465));
}

// The clock's stop starts the idle wait; heard trains in the dark are ignored; asleep again, the idle call restarts
// the clock.
void test_firefly_lapse_then_idle_restarts() {
    BehaviorGateConfig cfg = fireflyConfig();
    cfg.fireflyDarkMs = 5000;
    ResonantBehavior b = makeBehavior(cfg);
    b.update(0);
    b.update(1000);  // idle call, the clock awake to 7000
    TEST_ASSERT_TRUE(b.shouldStartChirp());
    play(b, 1000);
    unsigned long t = 1366;
    for (; t < 7000; ++t) {
        b.update(t);
        if (b.shouldStartChirp()) {
            play(b, t);
            t += 365;
        }
    }
    b.update(7000);
    TEST_ASSERT_EQUAL_STRING("dark", b.status(7000).fireflyMode);
    TEST_ASSERT_TRUE(Decision::ClockDark == b.handleOccurrenceVerdict(train(8000, 8165), 8165));
    // Dark to 12000; the idle wait (1 s) was pushed on by the train to 9165, the dark holds it to 12000.
    for (t = 7001; t < 12000; ++t) {
        b.update(t);
        TEST_ASSERT_FALSE(b.shouldStartChirp());
    }
    b.update(12000);
    TEST_ASSERT_TRUE(b.shouldStartChirp());
    TEST_ASSERT_EQUAL_STRING("idle", b.chirpRequestSourceName());
    TEST_ASSERT_EQUAL_STRING("awake", b.status(12000).fireflyMode);
}

// What the light announces: the idle call comes only from a sleeping clock, so awake or dark there is none to announce
// (the ring stayed dipped through a whole awake stretch, drift review 2026-12-20, X1).
void test_idle_call_can_come_only_from_a_sleeping_clock() {
    BehaviorGateConfig cfg = fireflyConfig();
    cfg.fireflyDarkMs = 5000;
    ResonantBehavior b = makeBehavior(cfg);
    b.update(0);
    TEST_ASSERT_TRUE(b.idleCallCanCome(0));  // asleep
    b.update(1000);  // the idle call, the clock awake to 7000
    play(b, 1000);
    b.update(2000);
    TEST_ASSERT_FALSE(b.idleCallCanCome(2000));
    for (unsigned long t = 2001; t < 7000; ++t) {
        b.update(t);
        if (b.shouldStartChirp()) {
            play(b, t);
            t += 365;
        }
    }
    b.update(7000);
    TEST_ASSERT_EQUAL_STRING("dark", b.status(7000).fireflyMode);
    TEST_ASSERT_FALSE(b.idleCallCanCome(7000));
    TEST_ASSERT_TRUE(b.idleCallCanCome(12001));  // asleep again

    // The other holds, and the clock's state means nothing with firefly off.
    b.setOutputsEnabled(false);
    TEST_ASSERT_FALSE(b.idleCallCanCome(12001));
    BehaviorGateConfig plain;
    plain.idleEnabled = true;
    TEST_ASSERT_TRUE(makeBehavior(plain).idleCallCanCome(0));
    plain.idleEnabled = false;
    TEST_ASSERT_FALSE(makeBehavior(plain).idleCallCanCome(0));
}

// Switching the rule set drops an answer waiting under the automaton.
void test_switch_on_drops_a_waiting_answer() {
    BehaviorGateConfig cfg;
    cfg.idleEnabled = false;
    cfg.levelMax = 0;
    cfg.waitAfterHeardMs = 500;
    ResonantBehavior b = makeBehavior(cfg);
    TEST_ASSERT_TRUE(Decision::ConsumedPattern == b.handleOccurrenceVerdict(train(835, 1000), 1000));
    cfg.firefly = true;
    b.configure(cfg);
    b.update(1600);
    TEST_ASSERT_FALSE(b.shouldStartChirp());
    TEST_ASSERT_TRUE(b.state() == ResonantBehavior::State::Idle);
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_free_run_calls_every_period);
    RUN_TEST(test_offset_drawn_once_from_the_random_source);
    RUN_TEST(test_advance_late_none_in_refractory);
    RUN_TEST(test_back_dating_from_the_train_start);
    RUN_TEST(test_absorption_aligns_to_the_heard_beat);
    RUN_TEST(test_train_before_the_own_call_wraps_without_a_double_call);
    RUN_TEST(test_excited_lapse_dark_then_asleep);
    RUN_TEST(test_dark_counts_from_the_stop);
    RUN_TEST(test_wake_join_and_random);
    RUN_TEST(test_k_zero_never_sleeps);
    RUN_TEST(test_firefly_off_is_the_answer_automaton);
    RUN_TEST(test_firefly_on_calls_from_the_clock);
    RUN_TEST(test_firefly_heard_train_wakes_and_is_not_answered);
    RUN_TEST(test_firefly_lapse_then_idle_restarts);
    RUN_TEST(test_idle_call_can_come_only_from_a_sleeping_clock);
    RUN_TEST(test_switch_on_drops_a_waiting_answer);
    return UNITY_END();
}
