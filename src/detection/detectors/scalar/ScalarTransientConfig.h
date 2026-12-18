#pragma once

#include <stdint.h>

#include "../../features/FeatureStream.h"

namespace detection {

/*
ScalarTransientConfig

The scalar detector's thresholds and gates, in the feature domains of
myspec 5.2 (Strength16 / FrequencyScore16 values and milliseconds). The
detector holds one of these (ScalarTransientDetector::setConfig); the profiles
in DetectionProfile.h set the shipped values; the live detection.scalar_*
params bind to the Node's copy (and the Analyzer's, through
app/ParamBindings.h), which is why the millisecond fields are uint32_t, the
registry's unsigned width on every build. The field initialisers here are the
fallback for a detector that was never configured, not a tuned set.
*/
struct ScalarTransientConfig {
    FeatureStreamId observedStream = FeatureStreamId::AmpEnvelope;
    float onsetDetectionThreshold = 18000.0f;
    float onsetReleaseThreshold = 12000.0f;
    uint32_t cooldownAfterOnsetMs = 50;
    uint32_t minTransientDurationMs = 0;
    uint32_t maxTransientDurationMs = 120;
    float minTransientPeakStrength = 8000.0f;
    uint32_t releaseDebounceMs = 20;
    bool requireCarrierQuality = false;
    bool requireMinStrength = false;
    float minMatchedMeanStrength = 0.0f;
    uint32_t minCoverageAboveReleaseMs = 0;
    uint32_t minLongestIslandMs = 0;
    uint32_t maxGapMs = 0;
    // A listener's own onset per pitch, at kOnsetPitchLowHz + i * kOnsetPitchStepHz; 0 = not set. How loud a
    // neighbour's call arrives depends on the pitch differently on each node (the 3000 / 3500 Hz ratio ran from 0.39
    // to 0.97 in the tryout room), so one onset per node holds for one pitch only
    // (decisions/2026-12-18-onset-per-pitch.md). A point per 250 Hz detector bin: between 500 Hz points, a straight
    // line missed resonance dips that dropped single neighbours (bench/sessions/2026-12-11-room-reach, ptest runs
    // 2026-12-18). onsetThresholdAt() reads it.
    static constexpr unsigned long kOnsetPitchLowHz = 2000;
    static constexpr unsigned long kOnsetPitchStepHz = 250;
    static constexpr unsigned kOnsetPitchPoints = 7;
    float onsetAtPitch[kOnsetPitchPoints] = {};
};

// The onset for a sound whose strongest bin is at hz: a straight line between the two nearest set points of
// onsetAtPitch, the nearest set point outside them, onsetDetectionThreshold when none is set or hz is 0 (no band).
inline float onsetThresholdAt(const ScalarTransientConfig& c, unsigned long hz) {
    int below = -1;
    int above = -1;
    for (unsigned i = 0; i < ScalarTransientConfig::kOnsetPitchPoints; ++i) {
        if (c.onsetAtPitch[i] <= 0.0f) {
            continue;
        }
        const unsigned long pointHz =
            ScalarTransientConfig::kOnsetPitchLowHz + i * ScalarTransientConfig::kOnsetPitchStepHz;
        if (pointHz <= hz) {
            below = static_cast<int>(i);
        }
        if (pointHz >= hz && above < 0) {
            above = static_cast<int>(i);
        }
    }
    if (hz == 0 || (below < 0 && above < 0)) {
        return c.onsetDetectionThreshold;
    }
    if (below < 0) {
        return c.onsetAtPitch[above];
    }
    if (above < 0 || above == below) {
        return c.onsetAtPitch[below];
    }
    const float lowHz =
        static_cast<float>(ScalarTransientConfig::kOnsetPitchLowHz +
                           static_cast<unsigned long>(below) * ScalarTransientConfig::kOnsetPitchStepHz);
    const float highHz =
        static_cast<float>(ScalarTransientConfig::kOnsetPitchLowHz +
                           static_cast<unsigned long>(above) * ScalarTransientConfig::kOnsetPitchStepHz);
    const float t = (static_cast<float>(hz) - lowHz) / (highHz - lowHz);
    return c.onsetAtPitch[below] + t * (c.onsetAtPitch[above] - c.onsetAtPitch[below]);
}

}  // namespace detection
