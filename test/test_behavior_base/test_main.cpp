/*
The base bin on the host (BEH-009 part 2; decisions/2026-10-29-wider-band-base-bin-per-node.md): the Node
hands Behavior the grid and a seed, the verdict carries the heard train's lowest bin, each own answer moves the base
one bin toward the base last heard (the glide), the automaton's rest scatters it. Runs in native-test-behavior.
*/
#include <unity.h>

#include <initializer_list>

#include "../../src/behavior/BehaviorProfile.h"
#include "../../src/behavior/ResonantBehavior.h"
#include "../../src/detection/evaluation/OccurrenceVerdict.h"

#include "../../src/behavior/ResonantBehavior.cpp"

namespace {

using Decision = ResonantBehavior::BehaviorDecision;

// The 8-bin band 2950-4700 with a 5-step train: bases 0..3 (2950, 3200, 3450, 3700).
constexpr uint32_t kLowHz = 2950;
constexpr uint32_t kSpacingHz = 250;
constexpr uint32_t kBases = 4;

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

detection::OccurrenceVerdict train(unsigned long heardAtMs, uint16_t lowestBinHz) {
    detection::OccurrenceVerdict v;
    v.type = detection::VerdictType::SinglePulse;
    v.accepted = true;
    v.proposalMatched = true;
    v.supportMatched = true;
    v.valid = true;
    v.primaryStartMs = heardAtMs - 215;
    v.primaryHeardAtMs = heardAtMs;
    v.primaryAcceptedMs = heardAtMs;
    v.primaryDurationMs = 215;
    v.primaryStrength = 9000.0f;
    v.primaryLowestBinHz = lowestBinHz;
    return v;
}

// Every train answered after the fixed wait (the automaton off), so each answer is one glide step.
BehaviorGateConfig answerEvery() {
    BehaviorGateConfig cfg;
    cfg.idleEnabled = false;
    cfg.levelMax = 0;
    return cfg;
}

ResonantBehavior make(const BehaviorGateConfig& cfg, uint32_t seed) {
    ResonantBehavior b;
    b.configure(cfg);
    b.resetState();
    b.setRandomSource(&scripted);
    b.setBaseGrid(kLowHz, kSpacingHz, kBases);
    b.seedBaseBin(seed);
    return b;
}

// Hear a train at `now`, let the wait pass, play the answer (165 ms) and its refractory; the base after it.
uint32_t answerTo(ResonantBehavior& b, unsigned long now, uint16_t lowestBinHz) {
    b.handleOccurrenceVerdict(train(now, lowestBinHz), now);
    b.update(now + 100);
    TEST_ASSERT_TRUE(b.shouldStartChirp());
    b.notifyChirpStarted(now + 100, 165);
    b.notifyChirpFinished(now + 265);
    b.update(now + 265 + 1000);  // past refractory and the suppression tail
    return b.baseBin();
}

}  // namespace

void setUp() {
    script({});
}
void tearDown() {}

// The seed lands on the grid: past the highest base it wraps around; a smaller grid pulls the base down with it.
void test_seed_lands_on_the_grid() {
    ResonantBehavior b = make(answerEvery(), 10);  // 10 % 4
    TEST_ASSERT_EQUAL_UINT32(2, b.baseBin());
    b.setBaseGrid(kLowHz, kSpacingHz, 2);
    TEST_ASSERT_EQUAL_UINT32(1, b.baseBin());
    b.setBaseGrid(0, 0, 0);  // single-target mode: no base
    TEST_ASSERT_EQUAL_UINT32(0, b.baseBin());
}

// The answer glides one bin per answer toward the base heard and stays once there.
void test_glide_one_bin_per_answer() {
    ResonantBehavior b = make(answerEvery(), 0);
    TEST_ASSERT_EQUAL_UINT32(1, answerTo(b, 1000, 3700));  // heard base 3
    TEST_ASSERT_EQUAL_UINT32(2, answerTo(b, 4000, 3700));
    TEST_ASSERT_EQUAL_UINT32(3, answerTo(b, 7000, 3700));
    TEST_ASSERT_EQUAL_UINT32(3, answerTo(b, 10000, 3700));
    TEST_ASSERT_EQUAL_UINT32(2, answerTo(b, 13000, 2950));  // and back down toward a lower one
    TEST_ASSERT_EQUAL_UINT32(4, b.status(13000).baseGlides);
}

// A train that started above the highest base (more bases elsewhere, or a cut start) counts as the highest; one
// without band bins (lowest 0, below the band) leaves the base heard unset, so nothing glides.
void test_heard_base_clamped_and_no_shape_ignored() {
    ResonantBehavior b = make(answerEvery(), 1);
    TEST_ASSERT_EQUAL_UINT32(1, answerTo(b, 1000, 0));
    TEST_ASSERT_EQUAL(-1, b.status(1000).baseHeard);
    TEST_ASSERT_EQUAL_UINT32(2, answerTo(b, 4000, 4700));  // bin 7 -> base 3
    TEST_ASSERT_EQUAL(3, b.status(4000).baseHeard);
    // A bin between two grid steps rounds to the nearer one.
    b.handleOccurrenceVerdict(train(8000, 3330), 8000);
    TEST_ASSERT_EQUAL(2, b.status(8000).baseHeard);
}

// Glide off (config): the base stays where it was seeded.
void test_no_glide_when_off() {
    BehaviorGateConfig cfg = answerEvery();
    cfg.baseGlide = false;
    ResonantBehavior b = make(cfg, 0);
    TEST_ASSERT_EQUAL_UINT32(0, answerTo(b, 1000, 3700));
    TEST_ASSERT_EQUAL_UINT32(0, b.status(1000).baseGlides);
}

// The automaton's rest scatters the base to a random one and forgets the base heard.
void test_rest_scatters_the_base() {
    BehaviorGateConfig cfg;
    cfg.idleEnabled = false;
    cfg.levelMax = 2;
    ResonantBehavior b = make(cfg, 0);
    script({1, 2});  // the first train declined (p = 1 / 2, draw 1), the scatter's draw 2
    TEST_ASSERT_EQUAL(Decision::DeclinedByLevel, b.handleOccurrenceVerdict(train(1000, 3700), 1000));
    TEST_ASSERT_EQUAL(3, b.status(1000).baseHeard);
    TEST_ASSERT_EQUAL(Decision::RestLevel, b.handleOccurrenceVerdict(train(1300, 3700), 1300));
    TEST_ASSERT_EQUAL_UINT32(2, b.baseBin());
    TEST_ASSERT_EQUAL(-1, b.status(1300).baseHeard);
    TEST_ASSERT_EQUAL_UINT32(1, b.status(1300).baseScatters);
}

// A scatter range k moves the base 1..k bins, folded back at the grid's edges.
void test_rest_scatter_within_a_range() {
    BehaviorGateConfig cfg;
    cfg.idleEnabled = false;
    cfg.levelMax = 2;
    cfg.baseScatterBins = 1;
    ResonantBehavior b = make(cfg, 0);
    script({1, 0, 1});  // declined; the scatter: step 1 + (0 % 1), direction draw 1 = down, folded to +1
    b.handleOccurrenceVerdict(train(1000, 3700), 1000);
    TEST_ASSERT_EQUAL(Decision::RestLevel, b.handleOccurrenceVerdict(train(1300, 3700), 1300));
    TEST_ASSERT_EQUAL_UINT32(1, b.baseBin());
}

// The rest's chance (behavior.switch_chance_pct): a draw under the chance moves the base, one at or over it keeps it.
void test_rest_switch_chance() {
    BehaviorGateConfig cfg;
    cfg.idleEnabled = false;
    cfg.levelMax = 2;
    cfg.switchChancePct = 20;
    ResonantBehavior kept = make(cfg, 0);
    script({1, 50});  // declined; the chance's draw 50: no move
    kept.handleOccurrenceVerdict(train(1000, 3700), 1000);
    TEST_ASSERT_EQUAL(Decision::RestLevel, kept.handleOccurrenceVerdict(train(1300, 3700), 1300));
    TEST_ASSERT_EQUAL_UINT32(0, kept.baseBin());
    TEST_ASSERT_EQUAL_UINT32(0, kept.status(1300).baseScatters);
    ResonantBehavior moved = make(cfg, 0);
    script({1, 10, 2});  // declined; the chance's draw 10: a move; the scatter's draw 2
    moved.handleOccurrenceVerdict(train(1000, 3700), 1000);
    moved.handleOccurrenceVerdict(train(1300, 3700), 1300);
    TEST_ASSERT_EQUAL_UINT32(2, moved.baseBin());
    TEST_ASSERT_EQUAL_UINT32(1, moved.status(1300).baseScatters);
}

// A rest's move held for the next idle call (behavior.switch_on_idle), and with behavior.switch_after_quiet_ms only
// for an idle call that follows that long without a heard train.
BehaviorGateConfig switchOnIdle(uint32_t quietMs) {
    BehaviorGateConfig cfg;
    cfg.levelMax = 2;
    cfg.restMs = 1000;
    cfg.idleEnabled = true;
    cfg.idleTimeoutMs = 1000;
    cfg.idleTimeVariationMs = 0;
    cfg.idleBlockedAfterHeardMs = 0;
    cfg.idleBlockedAfterOwnEmitMs = 0;
    cfg.switchOnIdle = true;
    cfg.switchAfterQuietMs = quietMs;
    return cfg;
}

void test_rest_switch_held_for_the_idle_call() {
    ResonantBehavior b = make(switchOnIdle(0), 0);
    script({3, 3, 3, 3, 3, 3, 3, 3});  // declined (3 % 2), the scatter's draw 3 % 4
    b.handleOccurrenceVerdict(train(1000, 3700), 1000);
    TEST_ASSERT_EQUAL(Decision::RestLevel, b.handleOccurrenceVerdict(train(1300, 3700), 1300));
    TEST_ASSERT_EQUAL_UINT32(0, b.baseBin());  // held: still the old pitch
    TEST_ASSERT_EQUAL_UINT32(0, b.status(1300).baseScatters);
    b.update(5000);
    b.update(7000);
    TEST_ASSERT_TRUE(b.shouldStartChirp());  // the idle call, on the new pitch
    TEST_ASSERT_EQUAL_UINT32(3, b.baseBin());
    TEST_ASSERT_EQUAL_UINT32(1, b.status(7000).baseScatters);
}

void test_rest_switch_waits_for_quiet() {
    ResonantBehavior b = make(switchOnIdle(10000), 0);
    script({3, 3, 3, 3, 3, 3, 3, 3});
    b.handleOccurrenceVerdict(train(1000, 3700), 1000);
    b.handleOccurrenceVerdict(train(1300, 3700), 1300);
    b.update(5000);
    b.update(7000);
    TEST_ASSERT_TRUE(b.shouldStartChirp());  // an idle call 5.7 s after the last train: too soon to switch
    TEST_ASSERT_EQUAL_UINT32(0, b.baseBin());
    b.notifyChirpStarted(7000, 165);
    b.notifyChirpFinished(7165);
    b.update(9000);
    b.update(12000);
    TEST_ASSERT_TRUE(b.shouldStartChirp());  // 10.7 s quiet: the held move comes with this call
    TEST_ASSERT_EQUAL_UINT32(3, b.baseBin());
    TEST_ASSERT_EQUAL_UINT32(1, b.status(12000).baseScatters);
}

// The held switch is the only move on its idle call: with a band per node, a node alone since its last idle call would
// wander on the same call too, and the pitch the switch chose would never sound (drift review 2026-12-20, X2).
void test_held_switch_does_not_wander_on_the_same_call() {
    BehaviorGateConfig cfg = switchOnIdle(10000);
    cfg.bandPerNode = true;
    ResonantBehavior b = make(cfg, 0);
    b.setBaseGrid(2200, 250, 8, 5);
    script({3, 3, 3, 3, 3, 3, 3, 3});  // declined; the rest's move is held
    b.handleOccurrenceVerdict(train(1000, 3700), 1000);
    b.handleOccurrenceVerdict(train(1300, 3700), 1300);
    b.update(5000);
    b.update(7000);
    TEST_ASSERT_TRUE(b.shouldStartChirp());  // too soon after a train: the old pitch, and nothing heard from here on
    TEST_ASSERT_EQUAL_UINT32(0, b.baseBin());
    b.notifyChirpStarted(7000, 165);
    b.notifyChirpFinished(7165);
    b.update(9000);
    script({3, 5, 5, 5});  // the switch draws 3; a wander on the same call would draw 5
    b.update(12000);
    TEST_ASSERT_TRUE(b.shouldStartChirp());
    TEST_ASSERT_EQUAL_UINT32(3, b.baseBin());
    TEST_ASSERT_EQUAL_UINT32(1, b.status(12000).baseScatters);
    TEST_ASSERT_EQUAL_UINT32(0, b.status(12000).baseWanders);
    b.notifyChirpStarted(12000, 165);
    b.notifyChirpFinished(12165);
    b.update(14000);
    script({5, 5});
    b.update(16000);  // still alone: the next idle call wanders as before
    TEST_ASSERT_TRUE(b.shouldStartChirp());
    TEST_ASSERT_EQUAL_UINT32(5, b.baseBin());
    TEST_ASSERT_EQUAL_UINT32(1, b.status(16000).baseWanders);
}

// A held switch ends with the setting that held it, and with a reset: it must not move the pitch much later.
void test_held_switch_dropped_when_off_or_reset() {
    for (int how = 0; how < 2; ++how) {
        ResonantBehavior b = make(switchOnIdle(0), 0);
        script({3, 3, 3, 3, 3, 3, 3, 3});
        b.handleOccurrenceVerdict(train(1000, 3700), 1000);
        TEST_ASSERT_EQUAL(Decision::RestLevel, b.handleOccurrenceVerdict(train(1300, 3700), 1300));
        if (how == 0) {
            BehaviorGateConfig off = switchOnIdle(0);
            off.switchOnIdle = false;
            b.configure(off);
        } else {
            b.resetState();
        }
        b.update(5000);
        b.update(7000);
        TEST_ASSERT_TRUE(b.shouldStartChirp());
        TEST_ASSERT_EQUAL_UINT32(0, b.baseBin());
        TEST_ASSERT_EQUAL_UINT32(0, b.status(7000).baseScatters);
    }
}

// Hearing while the outputs are off still notes the base heard; resetState keeps the base.
void test_outputs_off_hears_and_reset_keeps_the_base() {
    ResonantBehavior b = make(answerEvery(), 2);
    b.setOutputsEnabled(false);
    b.handleOccurrenceVerdict(train(1000, 3200), 1000);
    TEST_ASSERT_EQUAL(1, b.status(1000).baseHeard);
    b.resetState();
    TEST_ASSERT_EQUAL_UINT32(2, b.baseBin());
}

// A band per node: the listener's window is 5 bins from its base on the range 2200-4950 (8 bases). A
// sender above shows its lowest bin above the window's bottom; one below shows only its highest bin under the
// window's top; one level with it fills the window.
void test_band_per_node_reads_the_sender_from_lowest_and_highest() {
    BehaviorGateConfig cfg = answerEvery();
    cfg.bandPerNode = true;
    ResonantBehavior b = make(cfg, 0);
    b.setBaseGrid(2200, 250, 8, 5);
    b.seedBaseBin(3);  // window 2950-3950
    b.setOutputsEnabled(false);  // note the heard base only, no answer
    detection::OccurrenceVerdict above = train(1000, 3450);
    above.primaryHighestBinHz = 4450;
    b.handleOccurrenceVerdict(above, 1000);
    TEST_ASSERT_EQUAL(5, b.status(1000).baseHeard);
    detection::OccurrenceVerdict below = train(2000, 2950);  // a sender on base 1: 2700-3700, seen 2950-3450
    below.primaryHighestBinHz = 3450;
    b.handleOccurrenceVerdict(below, 2000);
    TEST_ASSERT_EQUAL(1, b.status(2000).baseHeard);
    detection::OccurrenceVerdict level = train(3000, 2950);
    level.primaryHighestBinHz = 3950;
    b.handleOccurrenceVerdict(level, 3000);
    TEST_ASSERT_EQUAL(3, b.status(3000).baseHeard);
}

// Alone since its last idle call, a node with a band per node calls from a random position; after hearing it stays.
void test_band_per_node_wanders_only_when_alone() {
    BehaviorGateConfig cfg = answerEvery();
    cfg.bandPerNode = true;
    cfg.idleEnabled = true;
    cfg.idleTimeoutMs = 1000;
    cfg.idleTimeVariationMs = 0;
    ResonantBehavior b = make(cfg, 0);
    b.setBaseGrid(2200, 250, 8, 5);
    b.seedBaseBin(0);
    script({5, 5, 5, 5, 5, 5, 5, 5});
    b.update(5000);
    b.update(7000);
    TEST_ASSERT_TRUE(b.shouldStartChirp());  // the idle call
    TEST_ASSERT_EQUAL_UINT32(5, b.baseBin());
    TEST_ASSERT_EQUAL_UINT32(1, b.status(7000).baseWanders);
    b.notifyChirpStarted(7000, 865);
    b.notifyChirpFinished(7865);
    b.update(8500);  // refractory over, back to Idle
    // A sender on base 6 (3700-4700) heard by the window at 5 (3450-4450): answered, gliding to 6.
    detection::OccurrenceVerdict heard = train(9000, 3700);
    heard.primaryHighestBinHz = 4450;
    b.handleOccurrenceVerdict(heard, 9000);
    b.update(9100);
    TEST_ASSERT_TRUE(b.shouldStartChirp());
    TEST_ASSERT_EQUAL_UINT32(6, b.baseBin());
    b.notifyChirpStarted(9100, 165);
    b.notifyChirpFinished(9265);
    // The next idle call: it heard something since the last one, so no wander.
    b.update(29000);  // Refractory -> Idle takes one pass
    b.update(30000);
    TEST_ASSERT_TRUE(b.shouldStartChirp());
    TEST_ASSERT_EQUAL_UINT32(6, b.baseBin());
    TEST_ASSERT_EQUAL_UINT32(1, b.status(30000).baseWanders);
}

// BEH-010: positions 50 Hz apart on 2500-3500 (21 for a one-pitch call), the window on the node's own note. The
// drift toward the heard call is driftStepHz per answer (50: one position), never past it; 0 stops it.
namespace {
uint32_t answerToWindow(ResonantBehavior& b, unsigned long now, uint16_t lowestHz, uint16_t highestHz) {
    detection::OccurrenceVerdict v = train(now, lowestHz);
    v.primaryHighestBinHz = highestHz;
    b.handleOccurrenceVerdict(v, now);
    b.update(now + 100);
    TEST_ASSERT_TRUE(b.shouldStartChirp());
    b.notifyChirpStarted(now + 100, 165);
    b.notifyChirpFinished(now + 265);
    b.update(now + 265 + 1000);
    return b.baseBin();
}
ResonantBehavior makeFine(uint32_t driftHz, uint32_t widen, uint32_t seed) {
    BehaviorGateConfig cfg = answerEvery();
    cfg.bandPerNode = true;
    cfg.baseStepHz = 50;
    cfg.driftStepHz = driftHz;
    cfg.listenWidenBins = widen;
    ResonantBehavior b = make(cfg, 0);
    b.setBaseGrid(2500, 50, 21, 1, 250, widen);
    b.seedBaseBin(seed);
    return b;
}
}  // namespace

void test_seed_wraps_around_the_positions() {
    ResonantBehavior b = makeFine(50, 1, 0);  // 21 positions, 2500-3500
    b.seedBaseBin(20);
    TEST_ASSERT_EQUAL_UINT32(3500, b.baseHz());
    b.seedBaseBin(21);
    TEST_ASSERT_EQUAL_UINT32(2500, b.baseHz());
    b.seedBaseBin(21 * 7 + 4);
    TEST_ASSERT_EQUAL_UINT32(2700, b.baseHz());
}

// BEH-011: the window counts the field, the reach decides the answer. A node on 3000 with a 125 Hz reach counts a
// train at 3250 toward its level but does not answer it; one on its own note it answers; reach 0 answers both.
namespace {
ResonantBehavior makeReach(uint32_t reachHz) {
    BehaviorGateConfig cfg = answerEvery();
    cfg.bandPerNode = true;
    cfg.baseStepHz = 50;
    cfg.driftStepHz = 50;
    cfg.listenWidenBins = 1;
    cfg.answerReachHz = reachHz;
    cfg.levelMax = 10;
    cfg.startChancePct = 100;
    cfg.answerJitterMs = 0;
    ResonantBehavior b = make(cfg, 0);
    b.setBaseGrid(2500, 50, 21, 1, 250, 1);
    b.seedBaseBin(10);  // 3000, window 2750-3250
    return b;
}
}  // namespace

void test_out_of_reach_is_counted_not_answered() {
    ResonantBehavior b = makeReach(125);
    TEST_ASSERT_EQUAL(Decision::OutOfReach, b.handleOccurrenceVerdict(train(1000, 3250), 1000));
    TEST_ASSERT_EQUAL_UINT32(1, b.level(1000));
    TEST_ASSERT_EQUAL_UINT32(1, b.status(1000).outOfReach);
    b.update(1100);
    TEST_ASSERT_FALSE(b.shouldStartChirp());
    TEST_ASSERT_EQUAL(Decision::ConsumedPattern, b.handleOccurrenceVerdict(train(2000, 3000), 2000));
    TEST_ASSERT_EQUAL_UINT32(2, b.level(2000));
    b.update(2100);
    TEST_ASSERT_TRUE(b.shouldStartChirp());
}

void test_reach_zero_answers_the_whole_window() {
    ResonantBehavior b = makeReach(0);
    TEST_ASSERT_EQUAL(Decision::ConsumedPattern, b.handleOccurrenceVerdict(train(1000, 3250), 1000));
    TEST_ASSERT_EQUAL_UINT32(0, b.status(1000).outOfReach);
}

// BEH-012: with the hold-off at 100 a waiting answer is dropped when another node's answer arrives first; one out of
// reach does not count as an answer to this call; at 0 the answer stays (the level's yield alone).
void test_hold_off_drops_a_waiting_answer() {
    BehaviorGateConfig cfg = answerEvery();
    cfg.bandPerNode = true;
    cfg.baseStepHz = 50;
    cfg.listenWidenBins = 1;
    cfg.answerReachHz = 125;
    cfg.holdOffPct = 100;
    cfg.waitAfterHeardMs = 1500;
    ResonantBehavior b = make(cfg, 0);
    b.setBaseGrid(2500, 50, 21, 1, 250, 1);
    b.seedBaseBin(10);  // 3000
    TEST_ASSERT_EQUAL(Decision::ConsumedPattern, b.handleOccurrenceVerdict(train(1000, 3000), 1000));
    TEST_ASSERT_EQUAL(Decision::OutOfReach, b.handleOccurrenceVerdict(train(1500, 3250), 1500));
    TEST_ASSERT_EQUAL(Decision::Yielded, b.handleOccurrenceVerdict(train(2000, 3000), 2000));
    TEST_ASSERT_EQUAL_UINT32(1, b.status(2000).heldOff);
    b.update(2600);
    TEST_ASSERT_FALSE(b.shouldStartChirp());

    cfg.holdOffPct = 0;
    ResonantBehavior c = make(cfg, 0);
    c.setBaseGrid(2500, 50, 21, 1, 250, 1);
    c.seedBaseBin(10);
    c.handleOccurrenceVerdict(train(1000, 3000), 1000);
    TEST_ASSERT_EQUAL(Decision::AlreadyScheduled, c.handleOccurrenceVerdict(train(2000, 3000), 2000));
    c.update(2600);
    TEST_ASSERT_TRUE(c.shouldStartChirp());
}

// BEH-014, call again. A node on 3000 Hz (reach 125) that passes a call on once and rests: chain length 2.
constexpr unsigned long kCallMs = 375;

BehaviorGateConfig passOnOnce(uint32_t callAgain) {
    BehaviorGateConfig cfg = answerEvery();
    cfg.levelMax = 2;
    cfg.startChancePct = 100;
    cfg.answerJitterMs = 0;
    cfg.restMs = 16000;
    cfg.bandPerNode = true;
    cfg.baseStepHz = 50;
    cfg.listenWidenBins = 1;
    cfg.answerReachHz = 125;
    cfg.callAgain = callAgain;
    cfg.callAgainAfterMs = 1200;
    return cfg;
}

ResonantBehavior makePassOn(const BehaviorGateConfig& cfg) {
    ResonantBehavior b = make(cfg, 0);
    b.setBaseGrid(2500, 50, 21, 1, 250, 1);
    b.seedBaseBin(10);
    return b;
}

// Runs from `from` to `to` in 10 ms steps and plays what is asked for; returns how many calls, the last one's start.
int playUntil(ResonantBehavior& b, unsigned long from, unsigned long to, unsigned long* lastStart = nullptr) {
    int calls = 0;
    for (unsigned long t = from; t <= to; t += 10) {
        b.update(t);
        if (b.shouldStartChirp()) {
            ++calls;
            if (lastStart != nullptr) {
                *lastStart = t;
            }
            b.notifyChirpStarted(t, kCallMs);
            b.notifyChirpFinished(t + kCallMs);
            t += kCallMs / 10 * 10;
        }
    }
    return calls;
}

void test_call_again_is_off_by_default() {
    TEST_ASSERT_EQUAL_UINT32(0, BehaviorGateConfig().callAgain);
    TEST_ASSERT_EQUAL_UINT32(0, shippedNodeBehavior().callAgain);
    ResonantBehavior b = makePassOn(passOnOnce(0));
    b.handleOccurrenceVerdict(train(1000, 3000), 1000);
    TEST_ASSERT_EQUAL(1, playUntil(b, 1000, 15000));
    TEST_ASSERT_EQUAL_UINT32(0, b.status(15000).calledAgain);
}

// Nobody heard after the own call: once more, although the node rests by then, and not a third time.
void test_call_again_when_nobody_passed_it_on() {
    ResonantBehavior b = makePassOn(passOnOnce(1));
    b.handleOccurrenceVerdict(train(1000, 3000), 1000);
    unsigned long first = 0;
    TEST_ASSERT_EQUAL(1, playUntil(b, 1000, 2000, &first));
    TEST_ASSERT_TRUE(b.resting(2000));
    const unsigned long due = first + kCallMs + 1200;
    TEST_ASSERT_EQUAL(0, playUntil(b, 2010, due - 10));
    b.update(due);
    TEST_ASSERT_TRUE(b.shouldStartChirp());
    TEST_ASSERT_EQUAL_STRING("again", b.chirpRequestSourceName());
    TEST_ASSERT_EQUAL(static_cast<int>(ResonantBehavior::SignalShape::NetworkSignal),
                      static_cast<int>(b.signalShape()));
    b.notifyChirpStarted(due, kCallMs);
    b.notifyChirpFinished(due + kCallMs);
    TEST_ASSERT_EQUAL(0, playUntil(b, due + kCallMs, 15000));
    TEST_ASSERT_EQUAL_UINT32(1, b.status(15000).calledAgain);
}

void test_call_again_twice() {
    ResonantBehavior b = makePassOn(passOnOnce(2));
    b.handleOccurrenceVerdict(train(1000, 3000), 1000);
    TEST_ASSERT_EQUAL(3, playUntil(b, 1000, 15000));
}

// A train within reach after the own call is the call passed on: no repeat, though the node rests and ignores it
// otherwise. One on another pitch, or one that began before the own call ended, is not.
void test_call_again_dropped_when_passed_on() {
    ResonantBehavior b = makePassOn(passOnOnce(1));
    b.handleOccurrenceVerdict(train(1000, 3000), 1000);
    playUntil(b, 1000, 2000);
    b.handleOccurrenceVerdict(train(2100, 3000), 2100);
    TEST_ASSERT_EQUAL(0, playUntil(b, 2110, 15000));

    ResonantBehavior other = makePassOn(passOnOnce(1));
    other.handleOccurrenceVerdict(train(1000, 3000), 1000);
    playUntil(other, 1000, 2000);
    other.handleOccurrenceVerdict(train(2100, 3250), 2100);
    TEST_ASSERT_EQUAL(1, playUntil(other, 2110, 15000));

    ResonantBehavior early = makePassOn(passOnOnce(1));
    early.handleOccurrenceVerdict(train(1000, 3000), 1000);
    unsigned long start = 0;
    playUntil(early, 1000, 2000, &start);
    const unsigned long heardAt = start + kCallMs + 100;  // began 115 ms before the own call's end
    early.handleOccurrenceVerdict(train(heardAt, 3000), heardAt);
    TEST_ASSERT_EQUAL(1, playUntil(early, 2010, 15000));
}

// The rest's pitch move waits for the repeat: the node listens for its call, and repeats it, on the pitch it went out
// on, and moves after that.
void test_call_again_holds_the_rests_pitch_move() {
    ResonantBehavior b = makePassOn(passOnOnce(1));
    script({3});
    b.handleOccurrenceVerdict(train(1000, 3000), 1000);
    playUntil(b, 1000, 2000);
    TEST_ASSERT_TRUE(b.resting(2000));
    TEST_ASSERT_EQUAL_UINT32(3000, b.baseHz());
    TEST_ASSERT_EQUAL(1, playUntil(b, 2010, 15000));
    TEST_ASSERT_EQUAL_UINT32(1, b.status(15000).baseScatters);

    ResonantBehavior passed = makePassOn(passOnOnce(1));
    script({3});
    passed.handleOccurrenceVerdict(train(1000, 3000), 1000);
    playUntil(passed, 1000, 2000);
    passed.handleOccurrenceVerdict(train(2100, 3000), 2100);
    TEST_ASSERT_EQUAL_UINT32(1, passed.status(2100).baseScatters);
}

// Muted while a repeat waits: it does not come late once the outputs are back. A self-test's chirp is not repeated.
void test_call_again_not_after_a_mute_nor_a_self_test() {
    ResonantBehavior b = makePassOn(passOnOnce(1));
    b.handleOccurrenceVerdict(train(1000, 3000), 1000);
    playUntil(b, 1000, 2000);
    b.setOutputsEnabled(false);
    b.setOutputsEnabled(true);
    TEST_ASSERT_EQUAL(0, playUntil(b, 2010, 15000));

    ResonantBehavior s = makePassOn(passOnOnce(1));
    s.requestTestChirp();
    TEST_ASSERT_EQUAL(1, playUntil(s, 1000, 15000));
}

void test_fine_positions_drift_a_step_toward_the_heard_call() {
    ResonantBehavior b = makeFine(50, 1, 5);  // 2750, window 2500-3000
    TEST_ASSERT_EQUAL_UINT32(2750, b.baseHz());
    // A caller at 3000 starts inside the window: heard position 10, one 50 Hz step per answer.
    TEST_ASSERT_EQUAL_UINT32(6, answerToWindow(b, 1000, 3000, 3000));
    TEST_ASSERT_EQUAL(10, b.status(1000).baseHeard);
    TEST_ASSERT_EQUAL_UINT32(2800, b.baseHz());
    TEST_ASSERT_EQUAL_UINT32(7, answerToWindow(b, 4000, 3050, 3050));  // its grid moved with it: 3050 is 2800 + 250
    // Seen on the window's bottom bin (2550 = 2800 - 250, the widening): the caller sits there, drift down.
    TEST_ASSERT_EQUAL_UINT32(6, answerToWindow(b, 7000, 2550, 2550));
    TEST_ASSERT_EQUAL(1, b.status(7000).baseHeard);
}

void test_fine_drift_size_and_off() {
    ResonantBehavior big = makeFine(250, 1, 5);  // a bin per answer on the fine grid: 5 positions, not past the heard
    TEST_ASSERT_EQUAL_UINT32(10, answerToWindow(big, 1000, 3000, 3000));
    TEST_ASSERT_EQUAL_UINT32(12, answerToWindow(big, 4000, 3100, 3100));  // heard 12, two positions away: stops there
    ResonantBehavior none = makeFine(0, 1, 5);
    TEST_ASSERT_EQUAL_UINT32(5, answerToWindow(none, 1000, 3000, 3000));
    TEST_ASSERT_EQUAL_UINT32(0, none.status(1000).baseGlides);
}

// The defaults are BEH-009: a bin grid, the window unwidened, a drift of one bin.
void test_fine_defaults_are_the_bin_grid() {
    BehaviorGateConfig cfg;
    TEST_ASSERT_EQUAL_UINT32(250, cfg.baseStepHz);
    TEST_ASSERT_EQUAL_UINT32(0, cfg.listenWidenBins);
    TEST_ASSERT_EQUAL_UINT32(250, cfg.driftStepHz);
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_band_per_node_reads_the_sender_from_lowest_and_highest);
    RUN_TEST(test_band_per_node_wanders_only_when_alone);
    RUN_TEST(test_seed_wraps_around_the_positions);
    RUN_TEST(test_out_of_reach_is_counted_not_answered);
    RUN_TEST(test_reach_zero_answers_the_whole_window);
    RUN_TEST(test_hold_off_drops_a_waiting_answer);
    RUN_TEST(test_call_again_is_off_by_default);
    RUN_TEST(test_call_again_when_nobody_passed_it_on);
    RUN_TEST(test_call_again_twice);
    RUN_TEST(test_call_again_dropped_when_passed_on);
    RUN_TEST(test_call_again_holds_the_rests_pitch_move);
    RUN_TEST(test_call_again_not_after_a_mute_nor_a_self_test);
    RUN_TEST(test_fine_positions_drift_a_step_toward_the_heard_call);
    RUN_TEST(test_fine_drift_size_and_off);
    RUN_TEST(test_fine_defaults_are_the_bin_grid);
    RUN_TEST(test_seed_lands_on_the_grid);
    RUN_TEST(test_glide_one_bin_per_answer);
    RUN_TEST(test_heard_base_clamped_and_no_shape_ignored);
    RUN_TEST(test_no_glide_when_off);
    RUN_TEST(test_rest_scatters_the_base);
    RUN_TEST(test_rest_scatter_within_a_range);
    RUN_TEST(test_rest_switch_chance);
    RUN_TEST(test_rest_switch_held_for_the_idle_call);
    RUN_TEST(test_rest_switch_waits_for_quiet);
    RUN_TEST(test_held_switch_does_not_wander_on_the_same_call);
    RUN_TEST(test_held_switch_dropped_when_off_or_reset);
    RUN_TEST(test_outputs_off_hears_and_reset_keeps_the_base);
    return UNITY_END();
}
