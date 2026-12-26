#include "ResonantBehavior.h"
#include "../app/TimingUtils.h"
#include "../detection/evaluation/VerdictNames.h"

/*
ResonantBehavior

Owns the local reaction state machine for the Resonant node.

Responsibilities:
- consume OccurrenceVerdict objects from the detection/classification layer
- decide whether a pattern should trigger sound output
- track wait, refractory, idle, and self-suppression timing
- expose behavior state and decision metadata for debug / analyzer output
- request chirps, but never emit audio directly

Does NOT:
- read raw audio samples
- perform occurrence detection or classification
- own hardware output implementation
- decide detector thresholds or feature extraction logic

File structure:
- lifecycle: resetState(), handleOccurrenceVerdict(), update(now)
- configuration: detection flags and timing setters/getters
- output / hooks: chirp requests, suppression gates, chirp lifecycle hooks
- inspection: state, counters, timestamps, and decision names

Timing roles:
- waitAfterHeardMs: delay before responding to a heard event
- refractoryAfterEmitMs: post-emit holdoff after chirp finish
- behavior suppression: block reactions to our own active chirp
- own-emit detection suppression: detection/analyzer-side tail window for ring-down
*/

namespace {
unsigned long randomIdleDelayMs(ResonantBehavior::RandomFn draw, unsigned long minMs, unsigned long maxMs) {
    if (maxMs <= minMs) {
        return minMs;
    }

    const unsigned long spanMs = maxMs - minMs + 1;
    return minMs + static_cast<unsigned long>(draw(static_cast<uint32_t>(spanMs)));
}

}

// The decision and, for a decision that blocks, the same value as the block reason; a go-ahead (ConsumedPattern,
// WouldEmit, Emitted) and None clear the block reason. One place for the pair.
void ResonantBehavior::setDecision(BehaviorDecision decision) {
    _last.decision = decision;
    const bool goAhead = decision == BehaviorDecision::None || decision == BehaviorDecision::ConsumedPattern ||
        decision == BehaviorDecision::WouldEmit || decision == BehaviorDecision::Emitted;
    _last.blockReason = goAhead ? BehaviorDecision::None : decision;
}

uint32_t ResonantBehavior::defaultRandom(uint32_t bound) {
    return bound == 0 ? 0U : static_cast<uint32_t>(random(static_cast<long>(bound)));
}

void ResonantBehavior::setRandomSource(RandomFn fn) {
    _random = fn != nullptr ? fn : &ResonantBehavior::defaultRandom;
    _firefly.setRandomSource(_random);
}

uint32_t ResonantBehavior::trainsIn(unsigned long durationMs, uint32_t unitMs) {
    if (unitMs == 0) {
        return 1U;
    }
    const unsigned long n = (durationMs + unitMs / 2) / unitMs;  // rounded to the nearest whole train
    return n < 1 ? 1U : (n > 3 ? 3U : static_cast<uint32_t>(n));
}

uint32_t ResonantBehavior::trainsInVerdict(const detection::OccurrenceVerdict& verdict) const {
    return trainsIn(verdict.primaryDurationMs, _heardTrainMs);
}

void ResonantBehavior::decayLevel(unsigned long now) {
    if (_config.levelDecayMs == 0) {
        return;
    }
    while (_level.count > 0 && timing::elapsedSince(now, _level.atMs, _config.levelDecayMs)) {
        _level.count--;
        _level.atMs += _config.levelDecayMs;
    }
}

bool ResonantBehavior::raiseLevel(unsigned long now, uint32_t events) {
    decayLevel(now);
    _level.count += events;
    _level.atMs = now;
    if (_level.count >= _config.levelMax) {
        _level.count = 0;
        return true;
    }
    return false;
}

bool ResonantBehavior::drawUnderP() {
    const uint32_t s = _config.startChancePct > 100U ? 100U : _config.startChancePct;
    if (s > 0) {
        // The ramp: s % at level 1, evenly up to 100 % at levelMax - 1 (the next event rests), as an exact integer
        // draw over 100 x (levelMax - 1); with levelMax 0 or 1 a constant s %.
        if (_config.levelMax <= 1) {
            return _random(100U) < s;
        }
        // The plateau shortens the ramp: it ends after ceil(steps x plateau / 100) steps, the chance stays 100 % beyond.
        const uint32_t full = _config.levelMax - 1U;
        const uint32_t plateau = _config.plateauPct < 1U ? 1U : (_config.plateauPct > 100U ? 100U : _config.plateauPct);
        uint32_t steps = (full * plateau + 99U) / 100U;
        steps = steps < 1U ? 1U : steps;
        const uint32_t above = _level.count > 1U ? (_level.count - 1U > steps ? steps : _level.count - 1U) : 0U;
        return _random(100U * steps) < s * steps + (100U - s) * above;
    }
    // p = (level + offset) / levelMax, as an exact integer draw: a uniform r in [0, levelMax) below level + offset.
    return _random(_config.levelMax) < _level.count + _config.levelOffset;
}

uint32_t ResonantBehavior::level(unsigned long now) const {
    if (_config.levelMax == 0) {
        return 0;
    }
    if (_config.levelDecayMs == 0 || _level.count == 0) {
        return _level.count;
    }
    const unsigned long steps = static_cast<unsigned long>(now - _level.atMs) / _config.levelDecayMs;
    return steps >= _level.count ? 0U : _level.count - static_cast<uint32_t>(steps);
}

unsigned long ResonantBehavior::declinedByLevel() const {
    return _counts.declinedByLevel;
}

unsigned long ResonantBehavior::yielded() const {
    return _counts.yielded;
}

void ResonantBehavior::resetState() {
    _state = State::Idle;
    _activityLevel = 0.0f;
    _heard = {};
    _timing = {};
    _last = {};
    _request = {};
    _counts = {};
    _idle.nextAtMs = 0;
    _lastFieldState = {};
    _rest = {};
    _level = {};
    _firefly.reset();
    _fireflyCallMs = 0;
    _again = {};
    _base.switchPending = false;
}

void ResonantBehavior::configure(const BehaviorGateConfig& profile) {
    // A live change of the idle timing (PARAM SET behavior.idle_timeout*_ms)
    // applies to the wait already running, counted from when it started, so a call
    // scheduled under a 60 s timeout does not still come at 60 s after the
    // timeout was set to 5 s.
    const bool idleChanged =
        profile.idleTimeoutMs != _config.idleTimeoutMs || profile.idleTimeVariationMs != _config.idleTimeVariationMs;
    const bool fireflyChanged = profile.firefly != _config.firefly;
    _config = profile;
    if (_config.callAgain == 0 || _config.firefly) {
        endCallAgain();
    }
    if (!_config.switchOnIdle) {
        _base.switchPending = false;  // held for an idle call that no longer takes it
    }
    if (idleChanged) {
        rescheduleIdleFromWaitStart();
    }
    applyFireflyConfig();
    if (fireflyChanged) {
        // A switch of the rule set (NET * PARAM SET behavior.firefly 1): the clock starts asleep, and an answer that
        // was waiting under the automaton is not played by the clock's rules.
        _firefly.reset();
        if (_state == State::HeardPattern) {
            _state = State::Idle;
            _heard = {};
        }
    }
}

void ResonantBehavior::applyFireflyConfig() {
    FireflyClock::Config c;
    c.periodMs = _config.fireflyPeriodMs;
    c.spreadPct = _config.fireflySpreadPct;
    c.couplingPct = _config.fireflyCouplingPct;
    c.awakePeriods = _config.fireflyAwakePeriods;
    c.darkMs = _config.fireflyDarkMs;
    c.wake = _config.fireflyWake;
    // The model's refractory is the call plus a hold after it (firefly.py: train_ms + refractory_ms); here the own
    // call's length as played, or the heard train's unit before the first one, plus the after-own refractory.
    const uint32_t callMs = _fireflyCallMs != 0 ? _fireflyCallMs : _heardTrainMs;
    c.refractoryMs = callMs + _config.refractoryAfterEmitMs;
    _firefly.configure(c);
    _firefly.setRandomSource(_random);
}

ResonantBehavior::BehaviorDecision ResonantBehavior::handleOccurrenceVerdict(const detection::OccurrenceVerdict& result,
                                                                             const detection::FieldState& field,
                                                                             unsigned long now) {
    if (!_outputsEnabled) {
        // Outputs off: a verdict must not leave Behavior in HeardPattern to fire late once on (issue #31).
        notePatternHeardWhileOutputsOff(result, now);
        return BehaviorDecision::None;
    }
    _lastFieldState = field;
    return handleOccurrenceVerdict(result, now);
}

ResonantBehavior::BehaviorDecision ResonantBehavior::handleOccurrenceVerdict(const detection::OccurrenceVerdict& result,
                                                                             unsigned long now) {
    if (!_outputsEnabled) {
        notePatternHeardWhileOutputsOff(result, now);
        return BehaviorDecision::None;
    }
    _counts.patternsReceived++;
    _last.verdictType = result.type;
    _last.patternHeardAtMs = result.primaryHeardAtMs != 0 ? result.primaryHeardAtMs : result.primaryStartMs;
    _last.decisionMs = now;
    _last.wouldEmit = false;

    if (!result.accepted) {
        _last.behaviorEligible = false;
        setDecision(BehaviorDecision::IgnoredInvalidPattern);
        _counts.patternsIgnoredInvalid++;
        return _last.decision;
    }

    if (result.valid) {
        // Heard, whatever the gates below decide: the idle call waits after any valid pattern, as on the outputs-off
        // path (blocked verdicts must count too, or an idle call could follow one at once).
        _timing.lastHeardPatternMs = result.primaryAcceptedMs != 0 ? result.primaryAcceptedMs : now;
        noteHeardBase(result);
        noteCallPassedOn(result, now);
    }
    if (!result.valid) {
        _last.behaviorEligible = false;
        if (result.rejectReason == detection::VerdictRejectReason::MissingSupport) {
            setDecision(BehaviorDecision::IgnoredMissingSupport);
        } else if (result.rejectReason == detection::VerdictRejectReason::SupportTooLow) {
            setDecision(BehaviorDecision::IgnoredSupportTooLow);
        } else {
            setDecision(BehaviorDecision::IgnoredInvalidPattern);
        }
        _counts.patternsIgnoredInvalid++;
        return _last.decision;
    }

    if (_config.firefly) {
        return handleFireflyVerdict(result, now);
    }

    _last.behaviorEligible = false;

    // The level automaton (BEH-008): every valid train heard outside a rest raises the level, whatever the gates
    // below decide; at the top the node rests and the level returns to 0.
    const bool automaton = _config.levelMax > 0;
    const bool drawsChance = automaton || _config.startChancePct > 0;  // levelMax 0 with a start chance: constant p
    if (automaton && !resting(now) && raiseLevel(now, trainsInVerdict(result))) {
        enterRest(now + _config.restMs, BehaviorDecision::RestLevel);
        setDecision(BehaviorDecision::RestLevel);
        _counts.blockedResting++;
        return _last.decision;
    }

    if (resting(now)) {
        // Hard pause: a busy network is not answered (rest decision, 2026-10-17).
        setDecision(BehaviorDecision::Resting);
        _counts.blockedResting++;
    } else if (!withinReach(result)) {
        // BEH-011: counted above, not answered; it neither starts an answer nor makes a waiting one yield.
        setDecision(BehaviorDecision::OutOfReach);
        _counts.outOfReach++;
    } else if (_state == State::Chirping) {
        setDecision(BehaviorDecision::OutputBusy);
        _counts.blockedOutputBusy++;
    } else if (_state == State::Refractory) {
        setDecision(BehaviorDecision::RefractoryAfterEmit);
        _counts.blockedRefractory++;
    } else if (_state == State::HeardPattern && _config.holdOffPct > 0 && _random(100U) < _config.holdOffPct) {
        // BEH-012, the hold-off: another node answered first (a train within reach while this answer waits), so this
        // one drops its own: call and response instead of several answering one call at once.
        _state = State::Idle;
        _heard = {};
        setDecision(BehaviorDecision::Yielded);
        _counts.yielded++;
        _counts.heldOff++;
    } else if (_state == State::HeardPattern && drawsChance && !drawUnderP()) {
        // The yield: another train came while this node's answer waits; it keeps the answer with p.
        _state = State::Idle;
        _heard = {};
        setDecision(BehaviorDecision::Yielded);
        _counts.yielded++;
    } else if (_state == State::HeardPattern) {
        setDecision(BehaviorDecision::AlreadyScheduled);
        _counts.blockedWaiting++;
    } else if (behaviorSuppressed(now)) {
        setDecision(BehaviorDecision::SelfSuppressed);
        _counts.blockedSelfSuppressed++;
    } else if (drawsChance && !drawUnderP()) {
        // Tentative at a low level: the train is heard (and counted) but not answered.
        setDecision(BehaviorDecision::DeclinedByLevel);
        _counts.declinedByLevel++;
    } else {
        _last.behaviorEligible = true;
        setDecision(BehaviorDecision::ConsumedPattern);
        _heard.detected = true;
        if (result.primaryStrength > _heard.strength) {
            _heard.strength = result.primaryStrength;
        }
        _heard.ms = result.primaryAcceptedMs != 0 ? result.primaryAcceptedMs : now;
        _last.patternHeardAtMs = _heard.ms;
        _timing.heardPatternStartedMs = now;
        _state = State::HeardPattern;
        // The fixed wait plus the automaton's random window (0 when off or set to 0): levelMax 0 keeps the plain
        // fixed wait; a spread chain wants the automaton on (a start chance of 100 answers every train).
        unsigned long windowMs = _config.answerJitterMs;
        if (automaton && _config.answerJitterShrinks && _level.count < _config.levelMax) {
            windowMs = windowMs * (_config.levelMax - _level.count) / _config.levelMax;
        }
        const unsigned long jitterMs = automaton && windowMs > 0 ? _random(static_cast<uint32_t>(windowMs) + 1U) : 0UL;
        _timing.waitUntilMs = now + _config.waitAfterHeardMs + jitterMs;
        scheduleNextIdle(now);
    }

    if (_last.decision == BehaviorDecision::OutputBusy || _last.decision == BehaviorDecision::RefractoryAfterEmit ||
        _last.decision == BehaviorDecision::AlreadyScheduled || _last.decision == BehaviorDecision::SelfSuppressed) {
        _last.patternHeardAtMs = _heard.ms != 0 ? _heard.ms : _last.patternHeardAtMs;
    }

    return _last.decision;
}

// BEH-013: the clock takes the valid train in reach. No level, no draw, no answer: the clock's phase decides the next
// call. The shared own-call deafness: a train that started at or after the own call's start while the call and its
// tail are suppressed may be the call itself; one that started before it was heard whole (detection drops a train
// cut by the own call), so it reaches the clock as in the model (firefly.py deaf_at).
ResonantBehavior::BehaviorDecision ResonantBehavior::handleFireflyVerdict(const detection::OccurrenceVerdict& result,
                                                                          unsigned long now) {
    _last.behaviorEligible = false;
    if (!withinReach(result)) {
        setDecision(BehaviorDecision::OutOfReach);
        _counts.outOfReach++;
        return _last.decision;
    }
    holdIdleOff(now);
    const unsigned long startMs = result.primaryStartMs != 0 ? result.primaryStartMs : now;
    if (behaviorSuppressed(now) && timing::atOrAfter(startMs, _timing.lastEmitMs)) {
        setDecision(BehaviorDecision::SelfSuppressed);
        _counts.blockedSelfSuppressed++;
        return _last.decision;
    }
    _last.behaviorEligible = true;
    switch (_firefly.heard(now, startMs)) {
        case FireflyClock::Heard::Woken:
            setDecision(BehaviorDecision::ClockWoken);
            break;
        case FireflyClock::Heard::Advanced:
            setDecision(BehaviorDecision::ClockAdvanced);
            break;
        case FireflyClock::Heard::Aligned:
            setDecision(BehaviorDecision::ClockAligned);
            break;
        case FireflyClock::Heard::Refractory:
            setDecision(BehaviorDecision::RefractoryAfterEmit);
            _counts.blockedRefractory++;
            break;
        case FireflyClock::Heard::Dark:
            _last.behaviorEligible = false;
            setDecision(BehaviorDecision::ClockDark);
            break;
    }
    return _last.decision;
}

// A heard train holds the idle call off (firefly.py: next_idle = max(next_idle, idle_after(now))): the idle call is
// for a quiet room, and only an asleep clock takes it.
void ResonantBehavior::holdIdleOff(unsigned long now) {
    const unsigned long at = now + randomIdleDelayMs(_random, idleMinMs(), idleMaxMs());
    if (_idle.nextAtMs == 0 || timing::after(at, _idle.nextAtMs)) {
        _idle.scheduledFromMs = now;
        _idle.nextAtMs = at;
    }
}

void ResonantBehavior::update(unsigned long now) {
    if (!_outputsEnabled) {
        return;  // as when the Node skips the call
    }
    const bool heardPatternDetected = _heard.detected;
    const float heardPatternStrength = _heard.strength;
    const unsigned long heardPatternMs = _heard.ms;

    _heard.detected = false;
    _heard.strength = 0.0f;
    _heard.ms = 0;

    _request.requested = false;
    _request.source = ChirpRequestSource::None;
    _request.pattern = ChirpPattern::Single;
    _activityLevel = heardPatternStrength;

    if (_idle.nextAtMs == 0) {
        scheduleNextIdle(now);
    }

    // Track the last heard pattern time so idle-triggered chirps do not fire while
    // the node is still hearing bursts.
    if (heardPatternDetected) {
        _timing.lastHeardPatternMs = heardPatternMs != 0 ? heardPatternMs : now;
    }

    // BEH-013: the clock runs whatever the state; its stop starts the idle wait (the model's idle call counts from
    // falling asleep), its completion is a call when the node is free.
    FireflyClock::Tick clock;
    if (_config.firefly) {
        clock = _firefly.update(now);
        if (clock.lapsed) {
            scheduleNextIdle(now);
        }
    }

    // --- state machine ---
    switch (_state) {

        case State::Idle:
            if (heardPatternDetected) {
                _timing.heardPatternStartedMs = now;
                _state = State::HeardPattern;
                _timing.waitUntilMs = now + _config.waitAfterHeardMs;
            } else if (_request.callPending && !resting(now)) {
                _request.callPending = false;
                _request.requested = true;
                _request.source = ChirpRequestSource::Call;
                _request.pattern = ChirpPattern::Single;
                _timing.lastEmitMs = now;
                _state = State::Chirping;
                if (_config.firefly && _firefly.asleep(now)) {
                    _firefly.startWithCall(now);  // RB CALL as a kick: the clock starts with it, as with an idle call
                }
            } else if (_request.testPending) {
                _request.testPending = false;
                _request.requested = true;
                _request.source = ChirpRequestSource::SelfTest;
                _request.pattern = ChirpPattern::Single;
                _timing.lastEmitMs = now;
                _state = State::Chirping;
            } else if (_again.waiting && timing::atOrAfter(now, _again.atMs)) {
                _again.waiting = false;
                _again.left--;
                _last.wouldEmit = true;
                setDecision(BehaviorDecision::WouldEmit);
                _request.requested = true;
                _request.source = ChirpRequestSource::Again;
                _request.pattern = ChirpPattern::Single;
                _timing.lastEmitMs = now;
                _state = State::Chirping;
                _counts.wouldEmit++;
                _counts.calledAgain++;
            } else if (_config.firefly && clock.call) {
                _last.wouldEmit = true;
                setDecision(BehaviorDecision::WouldEmit);
                _request.requested = true;
                _request.source = ChirpRequestSource::Firefly;
                _request.pattern = ChirpPattern::Single;
                _timing.lastEmitMs = now;
                _state = State::Chirping;
                _counts.wouldEmit++;
                glideBase();  // the clock's call is the node's network signal, as an answer: one step nearer the heard
            } else if (_config.firefly && !_firefly.asleep(now)) {
                // Awake or dark: the clock calls, the idle call waits for it to sleep.
            } else if (canIdle(now)) {
                _last.wouldEmit = true;
                setDecision(BehaviorDecision::WouldEmit);
                if (_base.switchPending && quietForSwitch(now)) {
                    _base.switchPending = false;
                    scatterBase();  // the rest's held move: this call is the first on the new pitch
                    _base.heardSinceIdle = false;  // and its only move: a wander here would lose that pitch
                } else {
                    wanderBase(now);  // a band per node: alone since the last call, this one goes out from elsewhere
                }
                _request.requested = true;
                _request.source = ChirpRequestSource::Idle;
                _request.pattern = ChirpPattern::Idle;
                _timing.lastEmitMs = now;
                _state = State::Chirping;
                _counts.wouldEmit++;
                scheduleNextIdle(now);
                if (_config.firefly) {
                    _firefly.startWithCall(now);  // asleep: the idle call starts the clock with itself
                }
            }
            break;

        case State::HeardPattern:
            // Wait after the transient settles, then respond.
            if (timing::atOrAfter(now, _timing.waitUntilMs)) {
                _last.wouldEmit = true;
                setDecision(BehaviorDecision::WouldEmit);
                _request.requested = true;
                _request.source = ChirpRequestSource::HeardPattern;
                _request.pattern = ChirpPattern::Single;
                _timing.lastEmitMs = now;
                _state = State::Chirping;
                _counts.wouldEmit++;
                glideBase();  // this answer already sounds one bin nearer the base heard
            }
            break;

        case State::Chirping:
            // wait for explicit chirp-finished feedback
            break;

        case State::Refractory:
            if (timing::elapsedSince(now, _timing.refractoryStartedMs, _config.refractoryAfterEmitMs)) {
                _state = State::Idle;
            }
            break;
    }
    if (clock.call && _request.source != ChirpRequestSource::Firefly) {
        // Busy (a call, a test chirp, the own refractory): this beat is not played. The clock restarted at now, so
        // the next call still comes on its beat.
        _counts.fireflySkipped++;
    }
}

void ResonantBehavior::rescheduleIdleFromWaitStart() {
    if (_idle.nextAtMs != 0) {
        scheduleNextIdle(_idle.scheduledFromMs);
    }
}

void ResonantBehavior::seedIdleSchedule(unsigned long now) {
    scheduleNextIdle(now);
}

bool ResonantBehavior::behaviorEligible() const {
    return _last.behaviorEligible;
}

// --- outputs ---

bool ResonantBehavior::shouldStartChirp() {
    return _outputsEnabled && _request.requested;
}

const char* ResonantBehavior::chirpRequestSourceName() const {
    switch (_request.source) {
        case ChirpRequestSource::None:
            return "none";
        case ChirpRequestSource::HeardPattern:
            return "heard_pattern";
        case ChirpRequestSource::Idle:
            return "idle";
        case ChirpRequestSource::SelfTest:
            return "selftest";
        case ChirpRequestSource::Call:
            return "call";
        case ChirpRequestSource::Firefly:
            return "firefly";
        case ChirpRequestSource::Again:
            return "again";
    }

    return "unknown";
}

void ResonantBehavior::requestTestChirp() {
    _request.testPending = true;
}

void ResonantBehavior::cancelTestChirp() {
    _request.testPending = false;
}

void ResonantBehavior::requestNetworkCall() {
    _request.callPending = true;
}

bool ResonantBehavior::networkCallPending() const {
    return _request.callPending;
}

bool ResonantBehavior::testChirpPending() const {
    return _request.testPending;
}

ChirpPattern ResonantBehavior::chirpPattern() const {
    return _request.pattern;
}

// The suppress deadlines are compared wrap-safe (issue #30). Until one has
// been set, its 0 is no deadline at all: an unset 0 would read as "in the
// future" once uptime ms passes 2^31 (24.8 days), so the *Armed flags gate
// the check instead of the 0.
bool ResonantBehavior::behaviorSuppressed(unsigned long now) const {
    return _timing.behaviorSuppressArmed && timing::beforeDeadline(now, _timing.behaviorSuppressUntilMs);
}

void ResonantBehavior::extendBehaviorSuppress(unsigned long suppressUntilMs) {
    if (!_timing.behaviorSuppressArmed || timing::after(suppressUntilMs, _timing.behaviorSuppressUntilMs)) {
        _timing.behaviorSuppressUntilMs = suppressUntilMs;
    }
    _timing.behaviorSuppressArmed = true;
}

ResonantBehavior::SignalShape ResonantBehavior::signalShape() const {
    // The self-test's chirps are the network signal too: with hop-train-only detection (DET-015) another node's
    // SELFTEST external would not hear a plain chirp.
    return (_request.source == ChirpRequestSource::HeardPattern || _request.source == ChirpRequestSource::Call ||
            _request.source == ChirpRequestSource::SelfTest || _request.source == ChirpRequestSource::Firefly ||
            _request.source == ChirpRequestSource::Again)
        ? SignalShape::NetworkSignal
        : SignalShape::Chirp;
}

void ResonantBehavior::notifyChirpStarted(unsigned long now, unsigned long emitSpanMs) {
    unsigned long suppressMs = _config.behaviorSuppressSelfChirpMs;
    if (_request.source == ChirpRequestSource::Idle && _config.idleBlockedAfterOwnEmitMs > suppressMs) {
        suppressMs = _config.idleBlockedAfterOwnEmitMs;
    }
    if (emitSpanMs > suppressMs) {
        suppressMs = emitSpanMs;  // the whole emission, then the tail from notifyChirpFinished
    }
    const unsigned long suppressUntilMs = now + suppressMs;
    extendBehaviorSuppress(suppressUntilMs);
    _timing.ownEmitDetectionSuppressUntilMs = suppressUntilMs;
    _timing.ownEmitDetectionSuppressArmed = true;
    setDecision(BehaviorDecision::Emitted);
    _counts.emitted++;

    if (_config.firefly) {
        // BEH-013: no level and no rest (the excited clock's dark is the clock's own); the call's length sets the
        // clock's refractory.
        if (emitSpanMs > 0 && emitSpanMs != _fireflyCallMs) {
            _fireflyCallMs = static_cast<uint32_t>(emitSpanMs);
            applyFireflyConfig();
        }
        return;
    }
    // BEH-014: a call of its own may be repeated; a repeat uses up what is left, a self-test's chirp asks nobody.
    if (_request.source == ChirpRequestSource::SelfTest) {
        endCallAgain();
    } else if (_request.source != ChirpRequestSource::Again) {
        _again.left = _config.callAgain;
    }
    // The level automaton: an own emission is one event; at the top the node rests from the end of this emission.
    if (_config.levelMax > 0 && raiseLevel(now, 1)) {
        enterRest(now + emitSpanMs + _config.restMs, BehaviorDecision::RestLevel);
    }
}

void ResonantBehavior::enterRest(unsigned long untilMs, BehaviorDecision reason) {
    if (!_rest.armed || timing::after(untilMs, _rest.untilMs)) {
        _rest.untilMs = untilMs;
    }
    _rest.armed = true;
    _rest.entered++;
    _rest.lastReason = reason;
    // The automaton's rest scatters the base (BEH-009), so a field that converged on one base spreads out again; with a
    // chance below 100 only sometimes, and with switchOnIdle held for the next idle call.
    if (reason == BehaviorDecision::RestLevel && _config.baseGlide && _base.count > 1) {
        const bool move = _config.switchChancePct >= 100 || _random(100) < _config.switchChancePct;
        if (move && _config.switchOnIdle) {
            _base.switchPending = true;
        } else if (move && (_again.left > 0 || _again.waiting)) {
            _again.moveHeld = true;
        } else if (move) {
            scatterBase();
        }
    }
    // Rest means no answers: one already scheduled is dropped, not played during the rest.
    if (_state == State::HeardPattern) {
        _state = State::Idle;
        _heard = {};
    }
}

bool ResonantBehavior::resting(unsigned long now) const {
    return _rest.armed && timing::beforeDeadline(now, _rest.untilMs);
}

bool ResonantBehavior::idleCallCanCome(unsigned long now) const {
    return _config.idleEnabled && _outputsEnabled && !resting(now) && (!_config.firefly || _firefly.asleep(now));
}

unsigned long ResonantBehavior::restUntilMs() const {
    return _rest.untilMs;
}
unsigned long ResonantBehavior::restsEntered() const {
    return _rest.entered;
}
ResonantBehavior::BehaviorDecision ResonantBehavior::lastRestReason() const {
    return _rest.lastReason;
}
unsigned long ResonantBehavior::blockedResting() const {
    return _counts.blockedResting;
}

void ResonantBehavior::notifyChirpFinished(unsigned long now) {
    if (_state == State::Chirping) {
        _timing.refractoryStartedMs = now;
        _timing.refractoryUntilMs = now + _config.refractoryAfterEmitMs;
        _timing.ownEmitDetectionSuppressUntilMs = now + _config.detectionSuppressTailMsOwnEmit;
        _timing.ownEmitDetectionSuppressArmed = true;
        _state = State::Refractory;

        const unsigned long suppressUntilMs = now + _config.detectionSuppressTailMsOwnEmit;
        extendBehaviorSuppress(suppressUntilMs);

        _again.waiting = _again.left > 0;
        _again.callEndMs = now;
        _again.atMs = now + _config.callAgainAfterMs;
        if (!_again.waiting) {
            endCallAgain();
        }
    }
}

// BEH-014: a train within reach that began after the own call ended is taken as the call passed on. One that began
// before it was another's call the own one overlapped, no answer to it.
void ResonantBehavior::noteCallPassedOn(const detection::OccurrenceVerdict& verdict, unsigned long now) {
    if (!_again.waiting || !withinReach(verdict)) {
        return;
    }
    const unsigned long startMs = verdict.primaryStartMs != 0 ? verdict.primaryStartMs : now;
    if (timing::atOrAfter(startMs, _again.callEndMs)) {
        endCallAgain();
    }
}

void ResonantBehavior::endCallAgain() {
    const bool move = _again.moveHeld;
    _again = {};
    if (move) {
        scatterBase();
    }
}

float ResonantBehavior::activity() const {
    return _activityLevel;
}

bool ResonantBehavior::isActive() const {
    return _activityLevel > 0.0f;
}

unsigned long ResonantBehavior::waitRemainingMs(unsigned long now) const {
    if (_state != State::HeardPattern) {
        return 0;
    }
    if (timing::beforeDeadline(now, _timing.waitUntilMs)) {
        return _timing.waitUntilMs - now;
    }
    return 0;
}

unsigned long ResonantBehavior::refractoryRemainingMs(unsigned long now) const {
    if (_state != State::Refractory) {
        return 0;
    }
    if (timing::beforeDeadline(now, _timing.refractoryUntilMs)) {
        return _timing.refractoryUntilMs - now;
    }
    return 0;
}

unsigned long ResonantBehavior::behaviorSuppressRemainingMs(unsigned long now) const {
    if (!_timing.behaviorSuppressArmed || timing::atOrAfter(now, _timing.behaviorSuppressUntilMs)) {
        return 0;
    }
    return _timing.behaviorSuppressUntilMs - now;
}

bool ResonantBehavior::outputBusy() const {
    return _state == State::Chirping;  // the one busy state (SoundOutput's own phase is output.phase)
}

bool ResonantBehavior::takeWouldEmit() {
    const bool result = _last.wouldEmit;
    _last.wouldEmit = false;
    return result;
}

ResonantBehavior::BehaviorDecision ResonantBehavior::lastDecision() const {
    return _last.decision;
}

ResonantBehavior::BehaviorDecision ResonantBehavior::lastBlockReason() const {
    return _last.blockReason;
}

const char* ResonantBehavior::lastDecisionName() const {
    return behaviorDecisionName(_last.decision);
}

const char* ResonantBehavior::lastBlockReasonName() const {
    return behaviorDecisionName(_last.blockReason);
}

detection::VerdictType ResonantBehavior::lastVerdictType() const {
    return _last.verdictType;
}

const char* ResonantBehavior::lastVerdictTypeName() const {
    return detection::verdictTypeName(_last.verdictType);
}

unsigned long ResonantBehavior::lastHeardMs() const {
    return _last.patternHeardAtMs;
}

unsigned long ResonantBehavior::lastEmitMs() const {
    return _timing.lastEmitMs;
}

unsigned long ResonantBehavior::waitUntilMs() const {
    return _timing.waitUntilMs;
}

unsigned long ResonantBehavior::refractoryUntilMs() const {
    return _timing.refractoryUntilMs;
}

unsigned long ResonantBehavior::ownEmitDetectionSuppressUntilMs() const {
    return _timing.ownEmitDetectionSuppressUntilMs;
}

bool ResonantBehavior::ownEmitDetectionSuppressed(unsigned long sampleTimeMs) const {
    // The start-time window alone (behaviorSuppressSelfChirpMs or
    // idleBlockedAfterOwnEmitMs) ends inside longer patterns: the 1.2 s idle
    // pattern's second pulse was heard as a valid occurrence (#20).
    // sampleTimeMs is AudioSamplePacket::timeMs, the deadline comes from
    // timebase::nowMs(): one axis (app/TimeBase.h), compared wrap-safe (#30).
    return _state == State::Chirping ||
        (_timing.ownEmitDetectionSuppressArmed &&
         timing::beforeDeadline(sampleTimeMs, _timing.ownEmitDetectionSuppressUntilMs));
}

bool ResonantBehavior::ownEmitSuppressArmed() const {
    return _timing.ownEmitDetectionSuppressArmed;
}

unsigned long ResonantBehavior::ownEmitSuppressUntilMs() const {
    return _timing.ownEmitDetectionSuppressUntilMs;
}

unsigned long ResonantBehavior::patternsReceived() const {
    return _counts.patternsReceived;
}

unsigned long ResonantBehavior::patternsIgnoredInvalid() const {
    return _counts.patternsIgnoredInvalid;
}

unsigned long ResonantBehavior::blockedOutputBusy() const {
    return _counts.blockedOutputBusy;
}

unsigned long ResonantBehavior::blockedRefractory() const {
    return _counts.blockedRefractory;
}

unsigned long ResonantBehavior::blockedWaiting() const {
    return _counts.blockedWaiting;
}

unsigned long ResonantBehavior::blockedSelfSuppressed() const {
    return _counts.blockedSelfSuppressed;
}

unsigned long ResonantBehavior::wouldEmitCount() const {
    return _counts.wouldEmit;
}

unsigned long ResonantBehavior::emittedCount() const {
    return _counts.emitted;
}

const char* ResonantBehavior::stateName() const {
    switch (_state) {
        case State::Idle:
            return "Idle";
        case State::HeardPattern:
            return "HeardPattern";
        case State::Chirping:
            return "Chirping";
        case State::Refractory:
            return "Refractory";
    }

    return "Unknown";
}


const char* ResonantBehavior::behaviorDecisionName(BehaviorDecision decision) {
    switch (decision) {
        case BehaviorDecision::None:
            return "none";
        case BehaviorDecision::ConsumedPattern:
            return "consumed_pattern";
        case BehaviorDecision::IgnoredInvalidPattern:
            return "ignored_invalid_pattern";
        case BehaviorDecision::IgnoredMissingSupport:
            return "ignored_missing_support";
        case BehaviorDecision::IgnoredSupportTooLow:
            return "ignored_support_too_low";
        case BehaviorDecision::OutputBusy:
            return "output_busy";
        case BehaviorDecision::RefractoryAfterEmit:
            return "refractory_after_emit";
        case BehaviorDecision::SelfSuppressed:
            return "self_suppressed";
        case BehaviorDecision::AlreadyScheduled:
            return "already_scheduled";
        case BehaviorDecision::Emitted:
            return "emitted";
        case BehaviorDecision::WouldEmit:
            return "would_emit";
        case BehaviorDecision::Resting:
            return "resting";
        case BehaviorDecision::DeclinedByLevel:
            return "declined_by_level";
        case BehaviorDecision::Yielded:
            return "yielded";
        case BehaviorDecision::RestLevel:
            return "rest_level";
        case BehaviorDecision::OutOfReach:
            return "out_of_reach";
        case BehaviorDecision::ClockWoken:
            return "clock_woken";
        case BehaviorDecision::ClockAdvanced:
            return "clock_advanced";
        case BehaviorDecision::ClockAligned:
            return "clock_aligned";
        case BehaviorDecision::ClockDark:
            return "clock_dark";
    }

    return "unknown";
}

void ResonantBehavior::scheduleNextIdle(unsigned long now) {
    _idle.scheduledFromMs = now;
    _idle.nextAtMs = now + randomIdleDelayMs(_random, idleMinMs(), idleMaxMs());
}

bool ResonantBehavior::canIdle(unsigned long now) const {
    if (!_config.idleEnabled) {
        return false;
    }
    if (resting(now)) {
        return false;
    }
    if (_idle.nextAtMs != 0 && timing::beforeDeadline(now, _idle.nextAtMs)) {
        return false;
    }
    if (!timing::elapsedSince(now, _timing.lastHeardPatternMs, _config.idleBlockedAfterHeardMs)) {
        return false;
    }
    if (!timing::elapsedSince(now, _timing.lastEmitMs, _config.idleBlockedAfterOwnEmitMs)) {
        return false;
    }
    return true;
}

unsigned long ResonantBehavior::idleMinMs() const {
    if (_config.idleTimeVariationMs >= _config.idleTimeoutMs) {
        return 0;
    }
    return _config.idleTimeoutMs - _config.idleTimeVariationMs;
}

unsigned long ResonantBehavior::idleMaxMs() const {
    return _config.idleTimeoutMs + _config.idleTimeVariationMs;
}

void ResonantBehavior::notePatternHeardWhileOutputsOff(const detection::OccurrenceVerdict& verdict, unsigned long now) {
    if (verdict.valid) {
        _timing.lastHeardPatternMs = verdict.primaryAcceptedMs != 0 ? verdict.primaryAcceptedMs : now;
        noteHeardBase(verdict);
    }
}

void ResonantBehavior::setBaseGrid(uint32_t lowHz, uint32_t spacingHz, uint32_t count, uint32_t windowBins,
                                   uint32_t binHz, uint32_t widenBins) {
    _base.lowHz = lowHz;
    _base.spacingHz = spacingHz;
    _base.count = count;
    _base.windowBins = windowBins;
    _base.binHz = binHz != 0 ? binHz : spacingHz;
    _base.widenBins = widenBins;
    if (count == 0) {
        _base.bin = 0;
        _base.heard = -1;
    } else if (_base.bin >= count) {
        _base.bin = count - 1;
    }
}

// A seed wraps around the positions the range has, so any seed is a valid start and a random one is spread over the
// whole range whatever its width (clamped, every seed past the top piled onto the highest position).
bool ResonantBehavior::withinReach(const detection::OccurrenceVerdict& verdict) const {
    if (_config.answerReachHz == 0 || _base.count == 0 || verdict.primaryLowestBinHz == 0) {
        return true;
    }
    const uint32_t own = baseHz();
    const uint32_t heard = verdict.primaryLowestBinHz;
    return (heard > own ? heard - own : own - heard) <= _config.answerReachHz;
}

void ResonantBehavior::seedBaseBin(uint32_t bin) {
    _base.bin = _base.count == 0 ? 0 : bin % _base.count;
}

// The heard train's lowest bin as a base index on this node's grid. A train that started above the highest base
// (a sender with more bases, or a cut start) counts as the highest; below the band it is ignored (shared band) or
// counts as the lowest (a band per node, whose window may reach below the range).
void ResonantBehavior::noteHeardBase(const detection::OccurrenceVerdict& verdict) {
    if (_base.count == 0 || _base.spacingHz == 0) {
        return;
    }
    // No band bins (a plain chirp) say nothing about a position; on the shared band nor does a start below it.
    if (verdict.primaryLowestBinHz == 0 || (_base.windowBins == 0 && verdict.primaryLowestBinHz < _base.lowHz)) {
        return;
    }
    _base.heardSinceIdle = true;
    // In Hz, the window on this node's own base note: the bins are binHz apart from it, the positions spacingHz.
    long heardHz = static_cast<long>(verdict.primaryLowestBinHz);
    if (_base.windowBins > 0 && verdict.primaryHighestBinHz > 0) {
        // A band per node: a train above the window's bottom starts inside it (its lowest bin is its start); one
        // reaching below ends inside it, its highest bin as far under the own call's top as it sits lower; one that
        // fills the window from bottom to top is read as this node's own position.
        const long bin = static_cast<long>(_base.binHz);
        const long own = static_cast<long>(baseHz());
        const long bottom = own - static_cast<long>(_base.widenBins) * bin;
        const long top = own + static_cast<long>(_base.windowBins + _base.widenBins - 1) * bin;
        const long callSpan = static_cast<long>(_base.windowBins - 1) * bin;
        const long highest = static_cast<long>(verdict.primaryHighestBinHz);
        heardHz = heardHz > bottom ? heardHz : (highest < top ? highest - callSpan : own);
    }
    const long step = static_cast<long>(_base.spacingHz);
    const long offset = heardHz - static_cast<long>(_base.lowHz);
    long index = offset >= 0 ? (offset + step / 2) / step : -((-offset + step / 2) / step);
    const long last = static_cast<long>(_base.count) - 1;
    _base.heard = index < 0 ? 0 : (index > last ? last : index);
}

void ResonantBehavior::wanderBase(unsigned long now) {
    if (_config.bandPerNode && _base.count > 1 && !_base.heardSinceIdle && quietForSwitch(now)) {
        _base.bin = _random(_base.count);
        _base.heard = -1;
        _base.wanders++;
    }
    _base.heardSinceIdle = false;
}

void ResonantBehavior::scatterBase() {
    if (_config.baseScatterBins == 0) {
        _base.bin = _random(_base.count);
    } else {
        // 1..k bins up or down, folded back inside the grid (in positions: a bin is binHz / spacingHz of them).
        const uint32_t perBin =
            _base.spacingHz > 0 && _base.binHz > _base.spacingHz ? _base.binHz / _base.spacingHz : 1U;
        const long step = 1 + static_cast<long>(_random(_config.baseScatterBins * perBin));
        long bin = static_cast<long>(_base.bin) + (_random(2) == 0 ? step : -step);
        const long top = static_cast<long>(_base.count) - 1;
        bin = bin < 0 ? -bin : (bin > top ? 2 * top - bin : bin);
        _base.bin = static_cast<uint32_t>(bin < 0 ? 0 : (bin > top ? top : bin));
    }
    _base.heard = -1;
    _base.scatters++;
}

bool ResonantBehavior::quietForSwitch(unsigned long now) const {
    return _config.switchAfterQuietMs == 0 ||
        timing::elapsedSince(now, _timing.lastHeardPatternMs, _config.switchAfterQuietMs);
}

// One answer's drift toward the base heard: driftStepHz in positions (at least one while it is on), never past it.
// With a band per node and its own grid; a shared band moves one bin, as BEH-009 does.
void ResonantBehavior::glideBase() {
    if (!_config.baseGlide || _base.heard < 0 || static_cast<uint32_t>(_base.heard) == _base.bin) {
        return;
    }
    uint32_t steps = 1;
    if (_config.bandPerNode && _base.spacingHz > 0) {
        if (_config.driftStepHz == 0) {
            return;
        }
        steps = (_config.driftStepHz + _base.spacingHz / 2) / _base.spacingHz;
        steps = steps == 0 ? 1 : steps;
    }
    const uint32_t heard = static_cast<uint32_t>(_base.heard);
    if (heard > _base.bin) {
        _base.bin = heard - _base.bin > steps ? _base.bin + steps : heard;
    } else {
        _base.bin = _base.bin - heard > steps ? _base.bin - steps : heard;
    }
    _base.glides++;
}

BehaviorStatus ResonantBehavior::status(unsigned long now) const {
    BehaviorStatus st;
    st.nowMs = now;
    st.stateName = stateName();
    st.idle = _state == State::Idle;
    st.outputsEnabled = _outputsEnabled;
    st.outputBusy = outputBusy();
    st.behaviorEligible = _last.behaviorEligible;
    st.config = _config;
    st.baseBin = _base.bin;
    st.baseHeard = _base.heard;
    st.baseGlides = _base.glides;
    st.baseScatters = _base.scatters;
    st.baseWanders = _base.wanders;
    st.lastDecisionName = lastDecisionName();
    st.lastBlockReasonName = lastBlockReasonName();
    st.lastVerdictTypeName = lastVerdictTypeName();
    st.lastHeardMs = _last.patternHeardAtMs;
    st.lastEmitMs = _timing.lastEmitMs;
    st.waitUntilMs = _timing.waitUntilMs;
    st.refractoryUntilMs = _timing.refractoryUntilMs;
    st.waitRemainingMs = waitRemainingMs(now);
    st.refractoryRemainingMs = refractoryRemainingMs(now);
    st.behaviorSuppressRemainingMs = behaviorSuppressRemainingMs(now);
    st.ownEmitSuppressArmed = _timing.ownEmitDetectionSuppressArmed;
    st.ownEmitSuppressUntilMs = _timing.ownEmitDetectionSuppressUntilMs;
    st.resting = resting(now);
    st.restUntilMs = _rest.untilMs;
    st.restsEntered = _rest.entered;
    st.level = level(now);
    st.declinedByLevel = _counts.declinedByLevel;
    st.yielded = _counts.yielded;
    st.outOfReach = _counts.outOfReach;
    st.heldOff = _counts.heldOff;
    st.calledAgain = _counts.calledAgain;
    st.lastRestReasonName = behaviorDecisionName(_rest.lastReason);
    st.blockedResting = _counts.blockedResting;
    st.patternsReceived = _counts.patternsReceived;
    st.patternsIgnoredInvalid = _counts.patternsIgnoredInvalid;
    st.blockedOutputBusy = _counts.blockedOutputBusy;
    st.blockedRefractory = _counts.blockedRefractory;
    st.blockedWaiting = _counts.blockedWaiting;
    st.blockedSelfSuppressed = _counts.blockedSelfSuppressed;
    st.wouldEmitCount = _counts.wouldEmit;
    st.emittedCount = _counts.emitted;
    st.fireflyMode = FireflyClock::modeName(_firefly.mode(now));
    st.fireflyPhasePermille = _firefly.phasePermille(now);
    st.fireflyPeriodMs = static_cast<unsigned long>(_firefly.periodMs() + 0.5f);
    st.fireflyAwakeRemainingMs = _firefly.awakeRemainingMs(now);
    st.fireflyDarkRemainingMs = _firefly.darkRemainingMs(now);
    const FireflyClock::Counters& fc = _firefly.counters();
    st.fireflyCalls = fc.calls;
    st.fireflyPulses = fc.pulses;
    st.fireflyAligned = fc.aligned;
    st.fireflyWoken = fc.woken;
    st.fireflyDark = fc.dark;
    st.fireflyLapses = fc.lapses;
    st.fireflySkipped = _counts.fireflySkipped;
    return st;
}
