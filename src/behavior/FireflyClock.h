#pragma once

#include <math.h>
#include <stdint.h>

/*
FireflyClock (BEH-013, decisions/2026-12-19-firefly-a-behavior-in-the-node.md)

The firefly rule set as a clock per node: the clock runs with its own period and asks for a call each time it
completes; a heard train advances it (Mirollo-Strogatz pulse coupling on a concave charge curve), instead of drawing
an answer. The rules are the desk model's (tools/sim/firefly.py, Node.pulse / step_excited / wake, with --excited;
docs/research/firefly-sync.md, "The excited clock"):

- the phase phi runs 0..1 over the own period T_i = T x (1 + spread x u), u in -1..1 drawn once per node, so equal
  clocks drift apart and drift is what ends a unison that no longer hears itself;
- a heard train acts on the phase the node had when the train started (full lag compensation, the verdict's
  primaryStartMs): inside the refractory after the own call (call length + the after-own refractory) nothing; else
  x = f(phi_p) + eps with f(phi) = ln(1 + (e^b - 1) phi) / b; x >= 1 takes the heard train's start as the own beat
  (no call now: the next one lands a period after the heard one), else phi := f^-1(x), moved forward by the lag;
- the excited clock: it runs only until awakeUntil; a heard train sets that K periods past itself, own calls do not;
  when it lapses the node is dark for darkMs (heard trains ignored), then asleep; asleep, an idle call (the
  Behavior's idle timing) starts it with that call, and a heard train wakes it at the heard beat (join) or at a
  random phase. K 0: always awake, no dark (the plain pulse-coupled clock).

Times are ms on Behavior's clock (src/app/TimeBase.h), compared wrap-safe. The lag compensation (1) and the curve's
concavity (b 3) are constants: the model needs the first at 1, the second is not a musical value (research note,
"Where it would live").

Owns: the phase, the own period's offset, awake / dark / asleep and their deadlines, its counters.
Does not: decide whether a verdict reaches it (Behavior's reach, deafness and outputs-off gates), play anything (the
Node composes, SoundOutput plays), or choose when an idle call is due (Behavior's idle schedule).

Pure, header-only (the host suites include ResonantBehavior.cpp directly); host-tested in test_firefly_clock.
*/
class FireflyClock {
public:
    // A uniform draw in [0, bound): Behavior's random source (random() on the board, scripted in the host tests).
    using RandomFn = uint32_t (*)(uint32_t bound);

    struct Config {
        uint32_t periodMs = 2000;
        uint32_t spreadPct = 2;     // the own period within +- this share of periodMs
        uint32_t couplingPct = 15;  // eps x 100: the charge a heard train adds
        uint32_t awakePeriods = 3;  // K; 0 = always awake, never dark
        uint32_t darkMs = 15000;
        uint32_t wake = 0;          // kWakeJoin or kWakeRandom
        uint32_t refractoryMs = 0;  // after the own call: its length plus the after-own refractory (Behavior's)
    };
    enum : uint32_t {
        kWakeJoin = 0,
        kWakeRandom = 1
    };
    static constexpr float kChargeB = 3.0f;

    enum class Mode : uint8_t {
        Asleep,
        Awake,
        Dark
    };
    enum class Heard : uint8_t {
        Woken,       // asleep: the clock started at the heard beat or a random phase
        Advanced,    // the phase moved forward (charge below 1)
        Aligned,     // the charge reached 1: the heard train's start is the own beat now
        Refractory,  // inside the refractory after the own call: no effect (it still keeps the clock awake)
        Dark,        // the dark after the clock stopped: ignored
    };
    struct Tick {
        bool call = false;    // the clock completed: call now (it restarted at now)
        bool lapsed = false;  // the excited clock stopped (now dark, or asleep with no dark)
    };
    struct Counters {
        unsigned long calls = 0;
        unsigned long pulses = 0;  // Advanced + Aligned
        unsigned long aligned = 0;
        unsigned long refractory = 0;
        unsigned long woken = 0;
        unsigned long dark = 0;
        unsigned long lapses = 0;
        unsigned long starts = 0;  // started by an idle call
    };

    void setRandomSource(RandomFn fn) { _random = fn; }
    void configure(const Config& c) { _config = c; }
    const Config& config() const { return _config; }
    // Back to asleep, the counters cleared; the own period's offset is kept (a node keeps its own tempo).
    void reset() {
        _mode = Mode::Asleep;
        _cycleStartMs = 0;
        _awakeUntilMs = 0;
        _darkUntilMs = 0;
        _counts = Counters();
    }
    // u in -1..1 (thousandths); without it the first start draws one from the random source.
    void setPeriodOffsetPermille(int32_t u) {
        _offsetPermille = u < -1000 ? -1000 : (u > 1000 ? 1000 : u);
        _offsetSeeded = true;
    }
    int32_t periodOffsetPermille() const { return _offsetPermille; }

    // The own period T_i in ms (at least 1).
    float periodMs() const {
        const float spread = static_cast<float>(_config.spreadPct) / 100.0f;
        const float t =
            static_cast<float>(_config.periodMs) * (1.0f + spread * static_cast<float>(_offsetPermille) / 1000.0f);
        return t < 1.0f ? 1.0f : t;
    }

    // Lapse and dark transitions first (a stop at awakeUntil comes before a call due at or after it), then the call.
    Tick update(unsigned long now) {
        Tick t;
        t.lapsed = settle(now);
        if (_mode != Mode::Awake) {
            return t;
        }
        if (phaseAt(now) >= 1.0f) {
            _cycleStartMs = now;
            _counts.calls++;
            t.call = true;
        }
        return t;
    }

    // The idle call while asleep: the clock starts with that call (phase 0 at now), awake K periods.
    void startWithCall(unsigned long now) {
        seedOffset();
        wake(now, 0.0f);
        _counts.starts++;
        _counts.calls++;
    }

    // A valid heard train that reached the clock: startMs is the train's start (the verdict's primaryStartMs; 0 or
    // later than now reads as now, no back-dating).
    Heard heard(unsigned long now, unsigned long startMs) {
        settle(now);
        const unsigned long lagMs = startMs == 0 || static_cast<long>(now - startMs) < 0 ? 0UL : now - startMs;
        if (_mode == Mode::Dark) {
            _counts.dark++;
            return Heard::Dark;
        }
        if (_mode == Mode::Asleep) {
            seedOffset();
            float phi = static_cast<float>(lagMs) / periodMs();
            if (_config.wake == kWakeRandom && _random != nullptr) {
                phi = static_cast<float>(_random(1000U)) / 1000.0f;
            }
            wake(now, phi < 1.0f ? phi : 0.0f);
            _counts.woken++;
            return Heard::Woken;
        }
        const Heard effect = pulse(now, lagMs);
        if (_config.awakePeriods > 0) {
            const unsigned long ext = now + awakeSpanMs();
            if (static_cast<long>(ext - _awakeUntilMs) > 0) {
                _awakeUntilMs = ext;
            }
        }
        return effect;
    }

    Mode mode(unsigned long now) const {
        if (_mode == Mode::Awake && lapsedAt(now)) {
            return darkAfterLapse() && static_cast<long>(now - (_awakeUntilMs + _config.darkMs)) < 0 ? Mode::Dark
                                                                                                     : Mode::Asleep;
        }
        if (_mode == Mode::Dark && static_cast<long>(now - _darkUntilMs) >= 0) {
            return Mode::Asleep;
        }
        return _mode;
    }
    bool asleep(unsigned long now) const { return mode(now) == Mode::Asleep; }
    static const char* modeName(Mode m) {
        switch (m) {
            case Mode::Asleep:
                return "asleep";
            case Mode::Awake:
                return "awake";
            case Mode::Dark:
                return "dark";
        }
        return "unknown";
    }
    // The phase in thousandths at now while awake (0 otherwise); may pass 1000 until the next update() calls.
    uint32_t phasePermille(unsigned long now) const {
        return mode(now) == Mode::Awake ? static_cast<uint32_t>(phaseAt(now) * 1000.0f) : 0U;
    }
    // ms left awake (0 when not awake, or always awake), and left dark.
    unsigned long awakeRemainingMs(unsigned long now) const {
        if (mode(now) != Mode::Awake || _config.awakePeriods == 0) {
            return 0;
        }
        return _awakeUntilMs - now;
    }
    unsigned long darkRemainingMs(unsigned long now) const {
        if (mode(now) != Mode::Dark) {
            return 0;
        }
        const unsigned long until = _mode == Mode::Dark ? _darkUntilMs : _awakeUntilMs + _config.darkMs;
        return until - now;
    }
    const Counters& counters() const { return _counts; }

    // The charge curve and its inverse (concave for b > 0).
    static float charge(float phi) { return logf(1.0f + (expf(kChargeB) - 1.0f) * phi) / kChargeB; }
    static float phaseOf(float x) { return (expf(kChargeB * x) - 1.0f) / (expf(kChargeB) - 1.0f); }

private:
    float phaseAt(unsigned long now) const { return static_cast<float>(now - _cycleStartMs) / periodMs(); }
    void setPhase(unsigned long now, float phi) {
        _cycleStartMs = now - static_cast<unsigned long>(phi * periodMs() + 0.5f);
    }
    unsigned long awakeSpanMs() const {
        return static_cast<unsigned long>(static_cast<float>(_config.awakePeriods) * periodMs() + 0.5f);
    }
    bool lapsedAt(unsigned long now) const {
        return _config.awakePeriods > 0 && static_cast<long>(now - _awakeUntilMs) >= 0;
    }
    bool darkAfterLapse() const { return _config.darkMs > 0; }

    // Awake -> dark at awakeUntil (the dark counts from there, whenever update() runs), dark -> asleep at its end.
    // True on the lapse.
    bool settle(unsigned long now) {
        bool lapsed = false;
        if (_mode == Mode::Awake && lapsedAt(now)) {
            _darkUntilMs = _awakeUntilMs + _config.darkMs;
            _mode = darkAfterLapse() ? Mode::Dark : Mode::Asleep;
            _counts.lapses++;
            lapsed = true;
        }
        if (_mode == Mode::Dark && static_cast<long>(now - _darkUntilMs) >= 0) {
            _mode = Mode::Asleep;
        }
        return lapsed;
    }

    void wake(unsigned long now, float phi) {
        _mode = Mode::Awake;
        setPhase(now, phi);
        _awakeUntilMs = now + awakeSpanMs();
    }

    void seedOffset() {
        if (!_offsetSeeded) {
            const int32_t u = _random != nullptr ? static_cast<int32_t>(_random(2001U)) - 1000 : 0;
            setPeriodOffsetPermille(u);
        }
    }

    // firefly.py Node.pulse with lag_comp 1.
    Heard pulse(unsigned long now, unsigned long lagMs) {
        const float t = periodMs();
        const float back = static_cast<float>(lagMs) / t;
        float phiP = phaseAt(now) - back;
        const bool wrapped = phiP < 0.0f;  // the heard train started before this node's own last call
        if (wrapped) {
            phiP += 1.0f;
        }
        if (phiP * t < static_cast<float>(_config.refractoryMs)) {
            _counts.refractory++;
            return Heard::Refractory;
        }
        _counts.pulses++;
        const float x = charge(phiP) + static_cast<float>(_config.couplingPct) / 100.0f;
        const bool aligned = x >= 1.0f;
        float next = aligned ? back : phaseOf(x) + back;
        if (wrapped && next >= 1.0f) {
            next -= 1.0f;  // that cycle's call already happened: shift the clock, don't call twice
        }
        setPhase(now, next);
        if (aligned) {
            _counts.aligned++;
            return Heard::Aligned;
        }
        return Heard::Advanced;
    }

    Config _config = {};
    RandomFn _random = nullptr;
    Mode _mode = Mode::Asleep;
    unsigned long _cycleStartMs = 0;
    unsigned long _awakeUntilMs = 0;
    unsigned long _darkUntilMs = 0;
    int32_t _offsetPermille = 0;
    bool _offsetSeeded = false;
    Counters _counts = {};
};
