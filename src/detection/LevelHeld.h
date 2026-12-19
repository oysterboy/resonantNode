#pragma once
/*
LevelHeld: how loud the detector input stayed for a given time, over a span (the Node's RB level line, once a
second). The onset is calibrated per listener; a calibration on the peak alone put it where a swelling or short call
crosses only near its end and is rejected as too short (bench/sessions/2026-12-18-short-call/notes.md, "The held
level"). held(ms) is the highest level the input was at or above for at least ms in the span, counted, not joined.

Time is kept per 0.5 dB step from kFloor up (256 bytes): the input arrives at an uneven rate, so each value adds the
ms since the previous one to its step, and held() sums from the top down.

Owns: the steps, the time per step. Does not: the span (the caller resets), the detector, the thresholds.
*/
#include <math.h>
#include <stdint.h>

namespace detection {

class LevelHeld {
public:
    static constexpr float kFloor = 256.0f;  // under the shared release (1500): quiet is not counted
    static constexpr unsigned kSteps = 128;  // 0.5 dB each: kFloor .. ~383000
    static constexpr uint32_t kMaxGapMs = 20;  // a longer pause between inputs counts as this much

    // A detector input and the ms since the previous one.
    void add(float value, uint32_t dtMs) {
        if (!(value >= kFloor) || dtMs == 0) {
            return;
        }
        if (dtMs > kMaxGapMs) {
            dtMs = kMaxGapMs;
        }
        int step = static_cast<int>(40.0f * log10f(value / kFloor));
        if (step >= static_cast<int>(kSteps)) {
            step = kSteps - 1;
        }
        const uint32_t sum = _ms[step] + dtMs;
        _ms[step] = sum > 0xFFFFu ? 0xFFFFu : static_cast<uint16_t>(sum);
    }

    // The lower edge of the highest step the input was at or above for at least ms; 0 if it never was.
    float held(uint32_t ms) const {
        if (ms == 0) {
            return 0.0f;
        }
        uint32_t sum = 0;
        for (int step = kSteps - 1; step >= 0; --step) {
            sum += _ms[step];
            if (sum >= ms) {
                return kFloor * powf(10.0f, static_cast<float>(step) / 40.0f);
            }
        }
        return 0.0f;
    }

    void reset() {
        for (unsigned i = 0; i < kSteps; ++i) {
            _ms[i] = 0;
        }
    }

private:
    uint16_t _ms[kSteps] = {};
};

}  // namespace detection
