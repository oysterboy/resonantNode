#pragma once

#include <math.h>
#include <stdint.h>

/*
JingleLight: what the node's light shows while a piece plays.

Each note lights the strip in the colour of its pitch class (the twelve semitones round the colour wheel, C red,
G green-cyan, so the harmony shows as colours that go together) at full brightness, falling to a lower level while
the note lasts; a rest or the gap closing a note is dim, so every note is a visible pulse. Idle (nothing loaded or
waiting for the start) is the warm steady glow of the echo shell, so a room of nodes looks alive before the song.
The 12 nodes light on the same beat because they sound on it.

Pure, header-only; host-tested in test/test_jingle_light.
Owns: the colour of one frame from the player's state.
Does not: know bytes, currents or the cap (src/hal/PixelStrip), or when notes start (Player).
*/
namespace jingle {

struct LightHsb {
    float hueDeg = 0.0f;
    float sat = 0.0f;
    float bright = 0.0f;
};

namespace light {
constexpr float kIdleHue = 35.0f;
constexpr float kIdleSat = 0.7f;
constexpr float kIdleBright = 0.15f;
constexpr float kRestBright = 0.04f;    // between notes: dark enough that the next one is a pulse
constexpr float kHoldBright = 0.35f;    // where a long note settles
constexpr float kDecayMs = 250.0f;      // from full to the hold level
}  // namespace light

inline float hueOfMidi(uint8_t midi) {
    return static_cast<float>((midi % 12) * 30);
}

// `playing`: a voice is running (after its start). `sounding`: the player says a tone is on, of pitch `midi`, since
// `noteAgeMs` ms.
inline LightHsb lightFrame(bool playing, bool sounding, uint8_t midi, uint32_t noteAgeMs) {
    LightHsb f;
    if (!playing) {
        f.hueDeg = light::kIdleHue;
        f.sat = light::kIdleSat;
        f.bright = light::kIdleBright;
        return f;
    }
    f.sat = 1.0f;
    if (!sounding) {
        f.hueDeg = light::kIdleHue;
        f.sat = light::kIdleSat;
        f.bright = light::kRestBright;
        return f;
    }
    f.hueDeg = hueOfMidi(midi);
    const float fall = expf(-static_cast<float>(noteAgeMs) / light::kDecayMs);
    f.bright = light::kHoldBright + (1.0f - light::kHoldBright) * fall;
    return f;
}

}  // namespace jingle
