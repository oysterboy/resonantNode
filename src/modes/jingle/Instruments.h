#pragma once

#include <math.h>
#include <stddef.h>
#include <stdint.h>

#include "Score.h"

/*
Instruments (jingle mode): what a voice sounds like, and the drum hits.

A pitched instrument is a few overtones over the fundamental and an envelope: the speaker carries a sine only from
about 140 Hz (Score.h), and overtones let the ear hear a lower note through them, which is what a bass on a small
speaker needs. Overtones at or above 0.45 of the sample rate are left out, so a high note does not alias (a high
voice thins toward a sine, as a real one does). The drums are short noise and pitch-swept clips, computed once at
boot into RAM. Still cheap synthesis by intent (docs/decisions/2026-12-15-jingle-instruments-and-drums.md).

Pure, header-only; host-tested in test/test_jingle_score.
Owns: the overtone levels and envelope of each instrument, the drum clips' samples.
Does not: play anything or own a task (JingleSynth does), parse the voice text (Score.h).
*/
namespace jingle {

constexpr size_t kMaxHarmonics = 8;

struct InstrumentShape {
    float harmonic[kMaxHarmonics];  // level of the fundamental (index 0) and its overtones
    uint16_t attackMs;              // rise from silence
    uint16_t decayMs;               // time constant of the fall after the attack; 0 = held at full level
    float sustain;                  // where a decaying note settles (0 = it dies away)
};

// Ordered as instrumentName() in Score.h. The levels are by ear on a 40 mm speaker, not a model of the real thing.
inline const InstrumentShape& instrumentShape(uint8_t id) {
    static const InstrumentShape kShapes[kInstrumentCount] = {
        {{1.0f, 0, 0, 0, 0, 0, 0, 0}, 5, 0, 1.0f},                                     // sine
        {{1.0f, 0.25f, 0.08f, 0.03f, 0, 0, 0, 0}, 25, 0, 1.0f},                        // flute: soft onset
        {{1.0f, 0.6f, 0.35f, 0.25f, 0.15f, 0, 0.1f, 0.08f}, 8, 0, 1.0f},               // organ
        {{1.0f, 0.5f, 0.33f, 0.25f, 0.2f, 0.17f, 0.14f, 0.12f}, 40, 0, 1.0f},          // string: saw-like, bowed in
        {{1.0f, 0.85f, 0.65f, 0.45f, 0.3f, 0.2f, 0.12f, 0.08f}, 30, 0, 1.0f},          // brass
        {{1.0f, 0.05f, 0.45f, 0.05f, 0.25f, 0.03f, 0.14f, 0.02f}, 15, 0, 1.0f},        // reed: odd overtones
        {{0.6f, 1.0f, 0.8f, 0.5f, 0.3f, 0.2f, 0.1f, 0.05f}, 10, 0, 1.0f},              // bass: overtones carry it
        {{1.0f, 0.6f, 0.4f, 0.25f, 0.15f, 0.1f, 0.05f, 0.03f}, 3, 350, 0.0f},          // pluck: harp, guitar
        {{1.0f, 0, 0.45f, 0, 0.25f, 0, 0.12f, 0}, 2, 700, 0.0f},                       // bell
        {{0.5f, 1.0f, 0.7f, 0.4f, 0.2f, 0.1f, 0, 0}, 4, 450, 0.0f},                    // timp: struck, low
        {{1.0f, 0, 0, 0, 0, 0, 0, 0}, 5, 0, 1.0f},                                     // drums: hits only
    };
    return kShapes[id < kInstrumentCount ? id : 0];
}

// How many overtones of `hz` stay below 0.45 of the sample rate (at least the fundamental).
inline size_t harmonicsBelowNyquist(uint32_t hz, uint32_t sampleRateHz) {
    if (hz == 0) {
        return 1;
    }
    const uint32_t limit = sampleRateHz * 45 / 100;
    size_t n = static_cast<size_t>(limit / hz);
    n = n < 1 ? 1 : (n > kMaxHarmonics ? kMaxHarmonics : n);
    return n;
}

// 1 / the sum of the used levels: a waveform of any shape peaks no higher than the plain sine.
inline float harmonicNorm(const InstrumentShape& shape, size_t used) {
    float sum = 0.0f;
    for (size_t i = 0; i < used; ++i) {
        sum += shape.harmonic[i];
    }
    return sum > 0.0f ? 1.0f / sum : 1.0f;
}

// The envelope's level `ms` after the note began (attack, then the fall toward sustain); the release is the writer's.
inline float envelopeAt(const InstrumentShape& shape, uint32_t ms) {
    if (shape.attackMs > 0 && ms < shape.attackMs) {
        return static_cast<float>(ms) / static_cast<float>(shape.attackMs);
    }
    if (shape.decayMs == 0) {
        return 1.0f;
    }
    const float t = static_cast<float>(ms - shape.attackMs) / static_cast<float>(shape.decayMs);
    return shape.sustain + (1.0f - shape.sustain) * expf(-t);
}

// ---- drums ----

// Length of each drum clip in ms, by DrumCode (index 0 unused).
inline uint32_t drumLengthMs(uint8_t code) {
    static const uint16_t kMs[kDrumCount] = {0, 140, 170, 45, 260, 520, 220};
    return code < kDrumCount ? kMs[code] : 0;
}

// A small deterministic noise source (xorshift32): the same hit sounds the same on every node and every time.
struct DrumNoise {
    uint32_t state = 0x9E3779B9u;
    float next() {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return static_cast<float>(static_cast<int32_t>(state)) / 2147483648.0f;
    }
};

// Fills `out` (count samples at sampleRateHz) with the hit, peaking near full scale; returns the samples written.
// The kick and tom are pitch sweeps with overtones (a small speaker has no thump, so the attack and the overtones
// carry them); the snare is a tone plus noise; the hats and crash are noise with the lows taken out.
inline size_t renderDrum(uint8_t code, int16_t* out, size_t count, uint32_t sampleRateHz) {
    const size_t n = static_cast<size_t>(drumLengthMs(code) * sampleRateHz / 1000U);
    const size_t len = n < count ? n : count;
    DrumNoise noise;
    noise.state ^= code * 2654435761u;
    float phase = 0.0f;
    float prevNoise = 0.0f;
    const float twoPi = 6.28318530718f;
    const float sr = static_cast<float>(sampleRateHz);
    for (size_t i = 0; i < len; ++i) {
        const float t = static_cast<float>(i) / sr;  // seconds
        float s = 0.0f;
        const float white = noise.next();
        const float bright = white - prevNoise;  // a first difference: the lows out, the hiss kept
        prevNoise = white;
        switch (code) {
            case kDrumKick:
            case kDrumTom: {
                const bool kick = code == kDrumKick;
                const float startHz = kick ? 190.0f : 260.0f;
                const float endHz = kick ? 60.0f : 150.0f;
                const float hz = endHz + (startHz - endHz) * expf(-t / (kick ? 0.03f : 0.05f));
                phase += twoPi * hz / sr;
                const float body = 0.55f * sinf(phase) + 0.3f * sinf(2.0f * phase) + 0.15f * sinf(3.0f * phase);
                const float click = t < 0.004f ? 0.5f * white : 0.0f;
                s = (body + click) * expf(-t / (kick ? 0.07f : 0.09f));
                break;
            }
            case kDrumSnare: {
                phase += twoPi * 190.0f / sr;
                const float tone = (0.6f * sinf(phase) + 0.4f * sinf(2.0f * phase)) * expf(-t / 0.04f);
                s = 0.45f * tone + 0.6f * white * expf(-t / 0.055f);
                break;
            }
            case kDrumHat:
                s = 0.8f * bright * expf(-t / 0.012f);
                break;
            case kDrumOpenHat:
                s = 0.7f * bright * expf(-t / 0.08f);
                break;
            case kDrumCrash:
                s = 0.7f * (0.7f * bright + 0.3f * white) * expf(-t / 0.22f);
                break;
            default:
                s = 0.0f;
                break;
        }
        s = s > 0.98f ? 0.98f : (s < -0.98f ? -0.98f : s);
        out[i] = static_cast<int16_t>(s * 32767.0f);
    }
    return len;
}

}  // namespace jingle
