#pragma once

#include <math.h>
#include <stdint.h>

#include "Score.h"

/*
JingleLight: what the node's light shows while a piece plays.

The colour follows how high a note is, so the room's grouping by register shows: red for the bass, through green, to
blue at the top of the tune, and paler toward white above that (the owner's choice, 2026-12-15). A drum hit flashes
in its drum's colour, off the notes' red-to-blue scale so a hit never reads as a note, and falls about as fast as the
drum sounds (kDrumLight). Each note flashes at full brightness and falls to a hold level over `decayMs`, so a long note stays visibly
lit and a short one is a pulse; a rest or the gap closing a note is dim. Idle (nothing loaded or waiting for the
start) is the warm steady glow of the echo shell. The levels are settings (JINGLE LIGHT), not params: the mode keeps
off the Node's param store (docs/decisions/2026-12-15-jingle-light-settings.md).

Pure, header-only; host-tested in test/test_jingle_light.
Owns: the colour of one frame from the player's state and the light settings.
Does not: know bytes, currents or the cap (src/hal/PixelStrip), or when notes start (Player).
*/
namespace jingle {

struct LightHsb {
    float hueDeg = 0.0f;
    float sat = 0.0f;
    float bright = 0.0f;
};

// The levels the room can set (JINGLE LIGHT), in percent and ms; the defaults are the build's.
struct LightSettings {
    uint8_t holdPct = 55;      // where a held note settles
    uint16_t decayMs = 1200;   // from the flash to the hold level
    uint8_t restPct = 4;       // between notes: dark enough that the next one is a pulse
    uint8_t idlePct = 15;      // before and after the piece
};

namespace light {
constexpr float kIdleHue = 35.0f;
constexpr float kIdleSat = 0.7f;
// The register's colour: red at kLowMidi and below, blue at kHighMidi, then white by kWhiteMidi. C3..C6 is where
// the pieces' voices live; spread over the whole range they would all come out green.
constexpr uint8_t kLowMidi = 48;    // c3
constexpr uint8_t kHighMidi = 84;   // c6
constexpr uint8_t kWhiteMidi = 96;  // c7
constexpr float kHighHue = 240.0f;
struct DrumLight {
    float hueDeg;
    float sat;
    float fallMs;  // the flash's time constant, about the drum's own length
};
// Indexed by DrumCode (0 unused): kick magenta, snare yellow, hat cyan, open hat teal, crash white, tom orange.
constexpr DrumLight kDrumLight[kDrumCount] = {
    {0.0f, 0.0f, 60.0f},    {300.0f, 1.0f, 120.0f}, {55.0f, 1.0f, 80.0f},  {185.0f, 1.0f, 35.0f},
    {160.0f, 1.0f, 180.0f}, {0.0f, 0.0f, 450.0f},   {25.0f, 1.0f, 140.0f},
};
}  // namespace light

// Hue and saturation of a pitch by its register.
inline void registerColour(uint8_t midi, float& hueDeg, float& sat) {
    if (midi <= light::kLowMidi) {
        hueDeg = 0.0f;
        sat = 1.0f;
        return;
    }
    if (midi <= light::kHighMidi) {
        hueDeg = light::kHighHue * static_cast<float>(midi - light::kLowMidi) /
            static_cast<float>(light::kHighMidi - light::kLowMidi);
        sat = 1.0f;
        return;
    }
    hueDeg = light::kHighHue;
    const float over =
        static_cast<float>(midi - light::kHighMidi) / static_cast<float>(light::kWhiteMidi - light::kHighMidi);
    sat = over >= 1.0f ? 0.0f : 1.0f - over;
}

// `playing`: a voice is running (after its start). `sounding`: a note or hit of `midi` (a pitch or a DrumCode) is on,
// since `noteAgeMs` ms.
inline LightHsb lightFrame(bool playing, bool sounding, uint8_t midi, uint32_t noteAgeMs,
                           const LightSettings& s = LightSettings()) {
    LightHsb f;
    if (!playing || !sounding) {
        f.hueDeg = light::kIdleHue;
        f.sat = light::kIdleSat;
        f.bright = static_cast<float>(playing ? s.restPct : s.idlePct) / 100.0f;
        return f;
    }
    const float hold = static_cast<float>(s.holdPct) / 100.0f;
    const float decay = s.decayMs > 0 ? static_cast<float>(s.decayMs) : 1.0f;
    if (isDrum(midi)) {
        // A hit is short: a flash in the drum's colour that falls with the drum, whatever the hold.
        const light::DrumLight& d = light::kDrumLight[midi];
        f.hueDeg = d.hueDeg;
        f.sat = d.sat;
        f.bright = expf(-static_cast<float>(noteAgeMs) / d.fallMs);
        return f;
    }
    registerColour(midi, f.hueDeg, f.sat);
    const float fall = expf(-static_cast<float>(noteAgeMs) / decay);
    f.bright = hold + (1.0f - hold) * fall;
    return f;
}

}  // namespace jingle
