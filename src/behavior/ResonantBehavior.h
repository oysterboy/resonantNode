#pragma once
#include <Arduino.h>

#include "../app/RingQueue.h"
#include "BehaviorProfile.h"
#include "BehaviorStatus.h"
#include "FireflyClock.h"
#include "../detection/field/FieldState.h"
#include "../detection/evaluation/OccurrenceVerdict.h"
#include "../output/OutputRequest.h"

/*
ResonantBehavior

Owns the local reaction state machine for ResonantNode.
Consumes OccurrenceVerdict and FieldState.
Decides behaviorEligible, blocking reasons, idle timing, wait/refractory/self-suppression,
and requested chirp pattern.
Owns two rule sets for when to call (decisions/2026-12-19-firefly-a-behavior-in-the-node.md): the answer automaton
(a heard train drawn against the level) and the firefly clock (FireflyClock, BEH-013), picked by config().firefly;
the gates, the base bin, the outputs gate, the status and the events are shared.

Does not inspect Occurrences, FeatureStreams, or detector internals.
Does not execute hardware output directly.
*/

class ResonantBehavior {
public:
    enum class BehaviorDecision {
        None,
        ConsumedPattern,
        IgnoredInvalidPattern,
        IgnoredMissingSupport,
        IgnoredSupportTooLow,
        OutputBusy,
        RefractoryAfterEmit,
        SelfSuppressed,
        AlreadyScheduled,
        Emitted,
        WouldEmit,
        // A verdict that arrived while resting (the rest itself: RestLevel below).
        Resting,
        // The level automaton (BEH-008): a heard train not answered (the draw against p), a pending answer dropped
        // because another verdict came first (the yield), the train that took the level to the top.
        DeclinedByLevel,
        Yielded,
        RestLevel,
        // BEH-011: a train heard (and counted toward the level) too far from the own note to be answered.
        OutOfReach,
        // BEH-013, the firefly clock: a heard train woke it, advanced it, made it take the heard beat, or came in the
        // dark after it stopped (ignored). A train inside its refractory is RefractoryAfterEmit.
        ClockWoken,
        ClockAdvanced,
        ClockAligned,
        ClockDark,
    };
    // A uniform draw in [0, bound); the Arduino random() on the board, a scripted source in the host tests.
    using RandomFn = uint32_t (*)(uint32_t bound);
    void setRandomSource(RandomFn fn);
    // The automaton's level at `now` (decay applied), 0 when it is off.
    uint32_t level(unsigned long now) const;
    // Heard trains in one verdict: a chord's answers that merged into one occurrence count by its duration (1..3),
    // in units of one train as a verdict reads it. The unit is the signal's, so the Node hands it in from the
    // output params (train length plus the room-tail margin of HopGapContract), as it hands in the base grid; a
    // constant here went stale when the signal became the 75 ms glide (review 2026-11-05 M1 / D6). 0: every verdict
    // counts one train (the echo modes, where a verdict is a clap or a phrase). Kept by resetState().
    void setHeardTrainMs(uint32_t ms) {
        _heardTrainMs = ms;
        applyFireflyConfig();
    }
    uint32_t heardTrainMs() const { return _heardTrainMs; }
    uint32_t trainsInVerdict(const detection::OccurrenceVerdict& verdict) const;
    static uint32_t trainsIn(unsigned long durationMs, uint32_t unitMs);

    // The base bin (BEH-009): where this node's network signal starts, as an index 0..count-1 into the bases the
    // Node's train fits under. The Node hands in the grid (band low edge, bin spacing, how many bases) and the seed
    // (the roster's or the stored output.hop_rotation); Behavior moves the base (the glide toward the base heard, the
    // scatter at rest) and the Node composes the train from baseBin(). count 0: no base (single-target mode).
    // windowBins: 0 for the shared band (the heard base is the train's lowest bin); n for a band per node, where the
    // listener's window is n bins from its base and a sender below shows only as a highest bin under the window's
    // top (the bank's peak never lands on a guard bin). spacingHz is the positions' grid; binHz the detector's bin
    // (0 = spacingHz) and widenBins the window's widening on each side (BEH-010: positions finer than a bin, the
    // window placed on the node's own base note).
    void setBaseGrid(uint32_t lowHz, uint32_t spacingHz, uint32_t count, uint32_t windowBins = 0, uint32_t binHz = 0,
                     uint32_t widenBins = 0);
    // The base's position in Hz (lowHz + bin x spacing); 0 without a grid.
    uint32_t baseHz() const { return _base.lowHz + _base.bin * _base.spacingHz; }
    void seedBaseBin(uint32_t bin);
    // BEH-011: whether a heard train starts within answerReachHz of the own base note (true with the reach 0 or
    // without a grid, as before the split).
    bool withinReach(const detection::OccurrenceVerdict& verdict) const;
    uint32_t baseBin() const { return _base.bin; }
    // Read-only, for the light: how many bases, the base last heard (-1 none), and the idle wait running (from, due;
    // nextAt 0 when none is scheduled). The idle call may still be held past the due time by the blocks in canIdle().
    uint32_t baseCount() const { return _base.count; }
    long baseHeard() const { return _base.heard; }
    unsigned long idleScheduledFromMs() const { return _idle.scheduledFromMs; }
    unsigned long idleNextAtMs() const { return _idle.nextAtMs; }
    // Whether an idle call can come at the wait's end: on, outputs on, not resting, and with behavior.firefly only while
    // the clock sleeps (update() holds the idle call while it is awake or dark).
    bool idleCallCanCome(unsigned long now) const;

    void resetState();
    void configure(const BehaviorGateConfig& profile);
    BehaviorDecision handleOccurrenceVerdict(const detection::OccurrenceVerdict& result, unsigned long now);
    // Outputs off (Settle, ListenForQuiet): a valid pattern still counts as
    // heard for idleBlockedAfterHeardMs, without entering HeardPattern
    // (issue #31 R2-12).
    void notePatternHeardWhileOutputsOff(const detection::OccurrenceVerdict& verdict, unsigned long now);
    BehaviorDecision handleOccurrenceVerdict(const detection::OccurrenceVerdict& result,
                                             const detection::FieldState& field, unsigned long now);
    void update(unsigned long now);
    void seedIdleSchedule(unsigned long now);

    // Outputs off (myspec 6.1 lists blocking reasons under Behavior): the Node's gate
    // (output.silent, the baseline's Settle / ListenForQuiet) handed in. While off, update() does nothing,
    // shouldStartChirp() is false, and a verdict goes to notePatternHeardWhileOutputsOff() (decision None, the
    // field state not taken). resetState() keeps it; default on.
    void setOutputsEnabled(bool enabled) {
        _outputsEnabled = enabled;
        if (!enabled) {
            endCallAgain();  // a repeat due while muted must not come late, once on
        }
    }
    bool outputsEnabled() const { return _outputsEnabled; }

    // One snapshot of the state, decisions, deadlines, rest and counters at `now`, for printing (BehaviorStatus.h).
    BehaviorStatus status(unsigned long now) const;

    // The gate timing as configured (configure() applies it in place; the
    // idle wait already running is rescheduled from its start when the idle
    // timing changes).
    const BehaviorGateConfig& config() const { return _config; }
    // Rest state: whether the node is resting at `now`, until when, how many
    // rests it has entered, what started the last one, and how many valid
    // verdicts it ignored while resting.
    bool resting(unsigned long now) const;
    unsigned long restUntilMs() const;
    unsigned long restsEntered() const;
    BehaviorDecision lastRestReason() const;
    unsigned long blockedResting() const;
    unsigned long declinedByLevel() const;
    unsigned long yielded() const;
    static const char* behaviorDecisionName(BehaviorDecision decision);
    bool behaviorEligible() const;

    // state output (for debug / LED)
    float activity() const;
    bool isActive() const;
    const char* stateName() const;
    // The state machine's state.
    enum class State {
        Idle,
        HeardPattern,
        Chirping,
        Refractory
    };
    State state() const { return _state; }
    unsigned long waitRemainingMs(unsigned long now) const;
    unsigned long refractoryRemainingMs(unsigned long now) const;
    unsigned long behaviorSuppressRemainingMs(unsigned long now) const;
    bool outputBusy() const;
    bool takeWouldEmit();
    BehaviorDecision lastDecision() const;
    BehaviorDecision lastBlockReason() const;
    const char* lastDecisionName() const;
    const char* lastBlockReasonName() const;
    detection::VerdictType lastVerdictType() const;
    const char* lastVerdictTypeName() const;
    unsigned long lastHeardMs() const;
    unsigned long lastEmitMs() const;
    unsigned long waitUntilMs() const;
    unsigned long refractoryUntilMs() const;
    unsigned long ownEmitDetectionSuppressUntilMs() const;
    // True while the node's own chirp may be in the given sample: for the
    // whole chirp (any pattern length) and the tail after it.
    bool ownEmitDetectionSuppressed(unsigned long sampleTimeMs) const;
    // The suppression's state, for RB STATUS: whether a deadline is armed and
    // where it lies on the ms axis (2026-10-17: a Node deaf for minutes).
    bool ownEmitSuppressArmed() const;
    unsigned long ownEmitSuppressUntilMs() const;
    unsigned long patternsReceived() const;
    unsigned long patternsIgnoredInvalid() const;
    unsigned long blockedOutputBusy() const;
    unsigned long blockedRefractory() const;
    unsigned long blockedWaiting() const;
    unsigned long blockedSelfSuppressed() const;
    unsigned long wouldEmitCount() const;
    unsigned long emittedCount() const;

    // Operator-requested chirp (SELFTEST, NODE-015). Behavior takes it the
    // next time update() runs in Idle, as a single chirp with the same
    // request -> Chirping -> notifyChirpFinished path and own-emit
    // suppression as a heard-pattern response; it never preempts a pending
    // response, a chirp or the refractory time.
    void requestTestChirp();
    void cancelTestChirp();
    bool testChirpPending() const;
    // Operator-requested network call (RB CALL): the node plays its
    // network signal (the hop train) as if answering, through the normal
    // request -> Chirping -> notifyChirpFinished path with own-emit
    // suppression and the own budget; taken in Idle like the test chirp. A
    // kick for "time to quiet" measurements; not taken while resting.
    void requestNetworkCall();
    bool networkCallPending() const;

    // ACTION request (SOUND resource)
    // Why the chirp was asked for.
    enum class ChirpRequestSource {
        None,
        HeardPattern,
        Idle,
        SelfTest,
        Call,
        Firefly,  // BEH-013: the firefly clock completed
        Again  // BEH-014: nobody was heard after the own call
    };
    bool shouldStartChirp();
    ChirpRequestSource chirpRequestSource() const { return _request.source; }
    const char* chirpRequestSourceName() const;
    ChirpPattern chirpPattern() const;
    // What the requested emission is for (BEH-005): the network signal (a
    // response to a heard pattern, played as the node's hop train inside
    // the shared band; also the self-test's chirps since DET-015) or a plain chirp (idle voice). Behavior
    // decides the kind; the Node wires the shape, SoundOutput performs it.
    enum class SignalShape {
        Chirp,
        NetworkSignal,
    };
    SignalShape signalShape() const;

    bool behaviorSuppressed(unsigned long now) const;

    // BEH-013: the firefly clock, read-only (its mode, phase and counters are in status() too).
    const FireflyClock& fireflyClock() const { return _firefly; }

    // Event handling. emitSpanMs: how long the emission sounds (a hop train
    // is longer than behaviorSuppressSelfChirpMs); own-emit suppression
    // covers at least that span (decisions/2026-10-09-own-emit-suppression-
    // whole-chirp.md). 0 = the configured suppress time alone.
    void notifyChirpStarted(unsigned long now, unsigned long emitSpanMs = 0);
    void notifyChirpFinished(unsigned long now);

private:
    // Moves the behavior-suppress deadline to suppressUntilMs if that is later.
    void extendBehaviorSuppress(unsigned long suppressUntilMs);
    void enterRest(unsigned long untilMs, BehaviorDecision reason);
    void noteHeardBase(const detection::OccurrenceVerdict& verdict);
    void glideBase();
    void wanderBase(unsigned long now);
    void scatterBase();
    bool quietForSwitch(
        unsigned long now) const;  // before an idle call: nothing heard since the last one -> a random base
    void setDecision(BehaviorDecision decision);
    // BEH-013: a valid verdict when the firefly clock decides; the clock's config from _config and the call length.
    BehaviorDecision handleFireflyVerdict(const detection::OccurrenceVerdict& result, unsigned long now);
    void applyFireflyConfig();
    void holdIdleOff(unsigned long now);

    // --- configured timing (BehaviorGateConfig.h documents the fields) ---
    BehaviorGateConfig _config = {};

    // --- rest (busy network) ---
    struct RestState {
        bool armed = false;
        unsigned long untilMs = 0;
        unsigned long entered = 0;
        BehaviorDecision lastReason = BehaviorDecision::None;
    };
    RestState _rest = {};

    // --- state machine ---
    State _state = State::Idle;
    float _activityLevel = 0.0f;
    detection::FieldState _lastFieldState = {};

    // The last heard pattern event, waiting for the wait-after-heard deadline.
    struct HeardInput {
        bool detected = false;
        float strength = 0.0f;
        unsigned long ms = 0;
    };
    HeardInput _heard = {};

    // --- timing: the moments and the deadlines the gates compare against ---
    struct Timing {
        unsigned long lastEmitMs = 0;
        unsigned long lastHeardPatternMs = 0;
        unsigned long heardPatternStartedMs = 0;
        unsigned long refractoryStartedMs = 0;
        unsigned long behaviorSuppressUntilMs = 0;
        unsigned long waitUntilMs = 0;
        unsigned long refractoryUntilMs = 0;
        unsigned long ownEmitDetectionSuppressUntilMs = 0;
        // True once the deadline above / behaviorSuppressUntilMs has been set
        // (wrap-safe compare; see behaviorSuppressed() in the .cpp).
        bool ownEmitDetectionSuppressArmed = false;
        bool behaviorSuppressArmed = false;
    };
    Timing _timing = {};

    // --- the last verdict and decision, for status and the analyzer ---
    struct LastDecision {
        detection::VerdictType verdictType = detection::VerdictType::None;
        unsigned long patternHeardAtMs = 0;
        unsigned long decisionMs = 0;
        BehaviorDecision decision = BehaviorDecision::None;
        BehaviorDecision blockReason = BehaviorDecision::None;
        bool behaviorEligible = false;
        bool wouldEmit = false;
    };
    LastDecision _last = {};

    // --- idle schedule ---
    struct IdleSchedule {
        unsigned long nextAtMs = 0;
        unsigned long scheduledFromMs = 0;  // when the current idle wait started; kept by resetState()
    };
    IdleSchedule _idle = {};

    // --- action latch: the chirp asked for, until the Node takes it ---
    struct ChirpRequest {
        bool requested = false;
        bool testPending = false;
        bool callPending = false;
        ChirpRequestSource source = ChirpRequestSource::None;
        ChirpPattern pattern = ChirpPattern::Single;
    };
    ChirpRequest _request = {};
    bool _outputsEnabled = true;  // setOutputsEnabled(); not reset by resetState()

    // --- counters ---
    struct Counters {
        unsigned long patternsReceived = 0;
        unsigned long patternsIgnoredInvalid = 0;
        unsigned long blockedOutputBusy = 0;
        unsigned long blockedRefractory = 0;
        unsigned long blockedWaiting = 0;
        unsigned long blockedSelfSuppressed = 0;
        unsigned long blockedResting = 0;
        unsigned long wouldEmit = 0;
        unsigned long emitted = 0;
        unsigned long declinedByLevel = 0;
        unsigned long yielded = 0;
        unsigned long outOfReach = 0;
        unsigned long heldOff = 0;
        unsigned long calledAgain = 0;
        unsigned long fireflySkipped = 0;  // the clock completed while not Idle (a test chirp, a call): no call
    };
    Counters _counts = {};

    // --- call again (BEH-014): the repeats left for the last own call, and the one waiting ---
    struct CallAgain {
        uint32_t left = 0;
        bool waiting = false;  // from the own call's end until a train is heard or the repeat goes out
        unsigned long callEndMs = 0;
        unsigned long atMs = 0;
        // The rest's pitch move (scatterBase) held until the repeat is settled: listening for the call passed on, and
        // the repeat itself, belong on the pitch the call went out on.
        bool moveHeld = false;
    };
    CallAgain _again = {};
    void endCallAgain();
    void noteCallPassedOn(const detection::OccurrenceVerdict& verdict, unsigned long now);

    // --- the level automaton (BEH-008) ---
    struct Level {
        uint32_t count = 0;
        unsigned long atMs = 0;  // the last event, the decay counts from here
    };
    Level _level = {};

    // --- the base bin (BEH-009); kept by resetState(), like the outputs gate ---
    struct Base {
        uint32_t lowHz = 0;
        uint32_t spacingHz = 0;
        uint32_t count = 0;
        uint32_t bin = 0;
        uint32_t windowBins = 0;
        uint32_t binHz = 0;  // the detector's bin (setBaseGrid; the spacing when the grid is a bin)
        uint32_t widenBins = 0;
        long heard = -1;  // the base last heard, as an index; -1 none since boot or the last scatter
        bool heardSinceIdle = false;
        bool switchPending = false;  // a rest's move held for the next idle call (switchOnIdle)
        unsigned long glides = 0;
        unsigned long scatters = 0;
        unsigned long wanders = 0;
    };
    Base _base = {};
    uint32_t _heardTrainMs = 0;  // setHeardTrainMs(); kept by resetState(), like the base grid
    // BEH-013: the clock, and the length of the last own call (its refractory counts from the call's start).
    FireflyClock _firefly;
    uint32_t _fireflyCallMs = 0;
    static uint32_t defaultRandom(uint32_t bound);  // random() on the board
    RandomFn _random = &ResonantBehavior::defaultRandom;
    void decayLevel(unsigned long now);
    bool raiseLevel(unsigned long now, uint32_t events);  // true: the level reached the top (and is back at 0)
    bool drawUnderP();  // true with the answer chance: the start chance's ramp, or (level + offset) / levelMax

    void scheduleNextIdle(unsigned long now);
    void rescheduleIdleFromWaitStart();
    bool canIdle(unsigned long now) const;
    unsigned long idleMinMs() const;
    unsigned long idleMaxMs() const;
};
