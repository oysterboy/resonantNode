#pragma once

#include <ParamRegistry.h>

#include "../app/ParamIds.h"
#include "../app/RuntimeDefaults.h"
#include "BehaviorProfile.h"

/*
BehaviorGateConfig's params: the config describes its own fields as behavior.* paths, ids
and ranges. The Node binds its live copy (a PARAM SET applies through ResonantBehavior::configure()).
*/
namespace param {

// behavior.*: one param per BehaviorGateConfig field (PAR-006).
// The paths are the snake_case field names; the RB BEHAV keys they replaced
// are mapped in decisions/2026-10-22-live-params-profile-reset-no-rb-behav.md.
inline void describeParams(ParamRegistry& registry, BehaviorGateConfig& b) {
    registry.addBool(ParamId::Behavior_IdleEnabled, ModuleId::Behavior, "behavior.call_enabled", &b.idleEnabled);
    registry.addUInt32(ParamId::Behavior_WaitAfterHeardMs, ModuleId::Behavior, "behavior.wait_after_heard_ms",
                       &b.waitAfterHeardMs, 0U, 10000U);
    registry.addUInt32(ParamId::Behavior_RefractoryAfterEmitMs, ModuleId::Behavior, "behavior.after_own_no_answer_ms",
                       &b.refractoryAfterEmitMs, 0U, 60000U);
    registry.addUInt32(ParamId::Behavior_SuppressSelfChirpMs, ModuleId::Behavior, "behavior.after_own_deaf_ms",
                       &b.behaviorSuppressSelfChirpMs, 0U, 10000U);
    registry.addUInt32(ParamId::Behavior_DetectionSuppressTailMs, ModuleId::Behavior, "behavior.after_own_tail_ms",
                       &b.detectionSuppressTailMsOwnEmit, 0U, 5000U);
    registry.addUInt32(ParamId::Behavior_IdleTimeoutMs, ModuleId::Behavior, "behavior.call_after_silence_ms",
                       &b.idleTimeoutMs, 0U, 3600000U);
    registry.addUInt32(ParamId::Behavior_IdleTimeoutVariationMs, ModuleId::Behavior,
                       "behavior.call_after_silence_spread_ms", &b.idleTimeVariationMs, 0U, 3600000U);
    registry.addUInt32(ParamId::Behavior_IdleBlockedAfterHeardMs, ModuleId::Behavior,
                       "behavior.call_blocked_after_heard_ms", &b.idleBlockedAfterHeardMs, 0U, 600000U);
    registry.addUInt32(ParamId::Behavior_IdleBlockedAfterOwnEmitMs, ModuleId::Behavior,
                       "behavior.call_blocked_after_own_ms", &b.idleBlockedAfterOwnEmitMs, 0U, 600000U);
    registry.addUInt32(ParamId::Behavior_RestMs, ModuleId::Behavior, "behavior.rest_ms", &b.restMs, 0U, 600000U);
    // The level automaton (BEH-008): L, the forgetting, the answer's random window. level_max 0 = off.
    // 500, not 32 (chosen 2026-11-05): the level counts every train heard, so four players pass 20 events in ~5 s.
    registry.addUInt32(ParamId::Behavior_LevelMax, ModuleId::Behavior, "behavior.chain_length", &b.levelMax, 0U, 500U);
    registry.addUInt32(ParamId::Behavior_LevelDecayMs, ModuleId::Behavior, "behavior.level_fall_ms", &b.levelDecayMs,
                       0U, 600000U);
    registry.addUInt32(ParamId::Behavior_AnswerJitterMs, ModuleId::Behavior, "behavior.answer_spread_ms",
                       &b.answerJitterMs, 0U, 10000U);
    // The start apart from the length (decisions/2026-11-05-start-chance-and-chain-length.md): the chance of
    // answering the first train in a quiet field, rising evenly to 100 % at the top; 0 = 1 / level_max.
    registry.addUInt32(ParamId::Behavior_StartChancePct, ModuleId::Behavior, "behavior.start_chance_pct",
                       &b.startChancePct, 0U, 100U);
    // The ramp's end (a plateau of certain answers from this share of the way up) and the spread's shrink with the
    // level (decisions/2026-11-06-param-review-owner-answers.md, 4); chain_length 0 still ignores the spread.
    registry.addUInt32(ParamId::Behavior_PlateauPct, ModuleId::Behavior, "behavior.plateau_pct", &b.plateauPct, 1U,
                       100U);
    registry.addBool(ParamId::Behavior_SpreadShrinks, ModuleId::Behavior, "behavior.spread_shrinks",
                     &b.answerJitterShrinks);
    // The base bin (BEH-009) and a band per node (decisions/2026-10-31-bands-per-node.md): the scatter's range, the
    // mode, the range it moves on.
    registry.addUInt32(ParamId::Behavior_BaseScatterBins, ModuleId::Behavior, "behavior.base_scatter_bins",
                       &b.baseScatterBins, 0U, 7U);
    // When a node changes pitch (BehaviorProfile.h): the rest's chance, held for the idle call, the quiet before.
    registry.addUInt32(ParamId::Behavior_SwitchChancePct, ModuleId::Behavior, "behavior.switch_chance_pct",
                       &b.switchChancePct, 0U, 100U);
    registry.addBool(ParamId::Behavior_SwitchOnIdle, ModuleId::Behavior, "behavior.switch_on_idle", &b.switchOnIdle);
    registry.addUInt32(ParamId::Behavior_SwitchAfterQuietMs, ModuleId::Behavior, "behavior.switch_after_quiet_ms",
                       &b.switchAfterQuietMs, 0U, 600000U);
    registry.addBool(ParamId::Behavior_BandPerNode, ModuleId::Behavior, "behavior.band_per_node", &b.bandPerNode);
    // Down to 250 Hz: measured 2026-11-04, a train on 300-1300 Hz was heard 40 / 40 on the desk, stronger than on
    // 950-1950 (bench/sessions/2026-11-04-lowband); 300-5000 is the range asked for. The room's low noise is untested.
    registry.addUInt32(ParamId::Behavior_BandRangeLowHz, ModuleId::Behavior, "behavior.band_range_low_hz",
                       &b.bandRangeLowHz, 250U, runtime::kMaxToneHz);
    registry.addUInt32(ParamId::Behavior_BandRangeHighHz, ModuleId::Behavior, "behavior.band_range_high_hz",
                       &b.bandRangeHighHz, 250U, runtime::kMaxToneHz);
    // BEH-010, with a band per node: the positions' grid in Hz (250 = a bin, BEH-009), the window's widening in bins on
    // each side (the bank holds 8: a 4-step call widened by 2 fills it, a one-pitch call by 3), the step toward the heard call per answer.
    registry.addUInt32(ParamId::Behavior_BaseStepHz, ModuleId::Behavior, "behavior.base_step_hz", &b.baseStepHz, 25U,
                       250U);
    registry.addUInt32(ParamId::Behavior_ListenWidenBins, ModuleId::Behavior, "behavior.listen_widen_bins",
                       &b.listenWidenBins, 0U, 3U);
    registry.addUInt32(ParamId::Behavior_DriftStepHz, ModuleId::Behavior, "behavior.drift_step_hz", &b.driftStepHz, 0U,
                       1000U);
    // BEH-011: how far from the own note a heard train may start and still be answered (0 = no limit).
    registry.addUInt32(ParamId::Behavior_AnswerReachHz, ModuleId::Behavior, "behavior.answer_reach_hz",
                       &b.answerReachHz, 0U, 2000U);
    // BEH-012: the chance a waiting answer is dropped when another node answers first (0 = off).
    registry.addUInt32(ParamId::Behavior_HoldOffPct, ModuleId::Behavior, "behavior.hold_off_pct", &b.holdOffPct, 0U,
                       100U);
    // BEH-014: call again when nobody passed the own call on: how often (0 = off), and how long after its end.
    registry.addUInt32(ParamId::Behavior_CallAgain, ModuleId::Behavior, "behavior.call_again", &b.callAgain, 0U, 5U);
    registry.addUInt32(ParamId::Behavior_CallAgainAfterMs, ModuleId::Behavior, "behavior.call_again_after_ms",
                       &b.callAgainAfterMs, 100U, 60000U);
    // BEH-013, the firefly clock (FireflyClock.h): on / off, period, spread, coupling, K, dark, wake rule.
    registry.addBool(ParamId::Behavior_Firefly, ModuleId::Behavior, "behavior.firefly", &b.firefly);
    registry.addUInt32(ParamId::Behavior_FireflyPeriodMs, ModuleId::Behavior, "behavior.firefly_period_ms",
                       &b.fireflyPeriodMs, 500U, 20000U);
    registry.addUInt32(ParamId::Behavior_FireflySpreadPct, ModuleId::Behavior, "behavior.firefly_spread_pct",
                       &b.fireflySpreadPct, 0U, 20U);
    registry.addUInt32(ParamId::Behavior_FireflyCouplingPct, ModuleId::Behavior, "behavior.firefly_coupling_pct",
                       &b.fireflyCouplingPct, 0U, 100U);
    registry.addUInt32(ParamId::Behavior_FireflyAwakePeriods, ModuleId::Behavior, "behavior.firefly_awake_periods",
                       &b.fireflyAwakePeriods, 0U, 20U);
    registry.addUInt32(ParamId::Behavior_FireflyDarkMs, ModuleId::Behavior, "behavior.firefly_dark_ms",
                       &b.fireflyDarkMs, 0U, 600000U);
    registry.addUInt32(ParamId::Behavior_FireflyWake, ModuleId::Behavior, "behavior.firefly_wake", &b.fireflyWake, 0U,
                       1U);
}

}  // namespace param
