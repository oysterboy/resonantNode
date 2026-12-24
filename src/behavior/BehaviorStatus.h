#pragma once

#include "BehaviorProfile.h"

/*
BehaviorStatus (docs/refactors/archive/node-split.md)

One snapshot of Behavior's state at `nowMs`, filled by ResonantBehavior::status(now) and printed by the Node
(RB STATUS, RB summary's behavior line, the BEH verdict and RB rest start lines, the boot "RB behavior" block,
RB CALL). The Node prints these values; it does not re-derive them. Names are Behavior's own (state, decisions,
verdict type); the decisions themselves stay in ResonantBehavior.

Plain data, no logic: what `status()` copies is exactly what the getters return.
*/
struct BehaviorStatus {
    unsigned long nowMs = 0;  // the time the time-dependent fields below were taken at

    // State machine.
    const char* stateName = "";
    bool idle = true;              // state == Idle
    bool outputsEnabled = true;    // setOutputsEnabled(): the Node's outputs-off gate as Behavior sees it
    bool outputBusy = false;       // Chirping
    bool behaviorEligible = false;

    // The gate timing as configured (the behavior.* params).
    BehaviorGateConfig config = {};

    // The last verdict and what Behavior made of it.
    const char* lastDecisionName = "";
    const char* lastBlockReasonName = "";
    const char* lastVerdictTypeName = "";
    unsigned long lastHeardMs = 0;
    unsigned long lastEmitMs = 0;

    // Deadlines and what is left of them at nowMs.
    unsigned long waitUntilMs = 0;
    unsigned long refractoryUntilMs = 0;
    unsigned long waitRemainingMs = 0;
    unsigned long refractoryRemainingMs = 0;
    unsigned long behaviorSuppressRemainingMs = 0;
    bool ownEmitSuppressArmed = false;
    unsigned long ownEmitSuppressUntilMs = 0;

    // Rest (busy network).
    bool resting = false;  // at nowMs
    unsigned long restUntilMs = 0;
    unsigned long restsEntered = 0;
    const char* lastRestReasonName = "";
    unsigned long blockedResting = 0;

    // The level automaton (BEH-008): the level at nowMs, trains heard but not answered, answers yielded.
    unsigned long level = 0;
    unsigned long declinedByLevel = 0;
    unsigned long yielded = 0;
    // BEH-011: trains counted but not answered, too far from the own note.
    unsigned long outOfReach = 0;
    // BEH-012: answers dropped because another train within reach came while they waited (part of yielded).
    unsigned long heldOff = 0;
    // BEH-014: own calls repeated because nobody was heard after them.
    unsigned long calledAgain = 0;
    // BEH-009: the base bin played, the base last heard (-1 none), glides and scatters so far.
    unsigned long baseBin = 0;
    long baseHeard = -1;
    unsigned long baseGlides = 0;
    unsigned long baseScatters = 0;
    unsigned long baseWanders = 0;  // a band per node: moves before an idle call after hearing nothing
    // BEH-013, the firefly clock (config.firefly): asleep / awake / dark, the phase in thousandths, the own period,
    // ms left awake and dark; its calls, heard trains that moved it (pulses), took the heard beat (aligned), woke it,
    // came in the dark, the stops (lapses), and completions skipped because the node was busy.
    const char* fireflyMode = "asleep";
    unsigned long fireflyPhasePermille = 0;
    unsigned long fireflyPeriodMs = 0;
    unsigned long fireflyAwakeRemainingMs = 0;
    unsigned long fireflyDarkRemainingMs = 0;
    unsigned long fireflyCalls = 0;
    unsigned long fireflyPulses = 0;
    unsigned long fireflyAligned = 0;
    unsigned long fireflyWoken = 0;
    unsigned long fireflyDark = 0;
    unsigned long fireflyLapses = 0;
    unsigned long fireflySkipped = 0;

    // Counters since the last resetState().
    unsigned long patternsReceived = 0;
    unsigned long patternsIgnoredInvalid = 0;
    unsigned long blockedOutputBusy = 0;
    unsigned long blockedRefractory = 0;
    unsigned long blockedWaiting = 0;
    unsigned long blockedSelfSuppressed = 0;
    unsigned long wouldEmitCount = 0;
    unsigned long emittedCount = 0;
};
