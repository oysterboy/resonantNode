#pragma once

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/*
Room capture by radio (owner 2026-12-17: a map of the room's echo, the own call and the neighbours' calls, with
nobody at the boards). Two diagnostics over the raw mic, upstream of detection, so the Node's own call is captured
too (detection is suppressed while it plays, the mic is not). Both are pure and host-tested (test_room_capture);
the Node owns the storage and the commands (RB TRACE, RB CLIP).

LevelTrace: the level in fixed windows (8 ms), broadband and at one frequency (a Goertzel, ~fs/window wide), in a
ring of the last windows. hold() freezes a copy, so a broadcast hold gives every node's view of the same moment
and the replies can come back one by one. A value is 2 x dB re one LSB of the 24-bit sample, 0..255.

ClipRecorder: the next n samples, G.711 mu-law (8 bit, ~13 bit of range), read back in pieces as base64: the radio
carries ~1 KB/s of reply text, so a second of 16 kHz audio takes about 20 s to fetch.

Owns: the windowing, the ring, the encoding. Does not: the storage's lifetime, the radio, the command syntax.
*/

namespace room_capture {

// 2 x dB re 1 LSB, clamped to 0..255; amplitude in LSB of the 24-bit sample.
inline uint8_t halfDb(float amplitude) {
    if (!(amplitude > 1.0f)) {
        return 0;
    }
    const float v = 40.0f * log10f(amplitude);  // 2 x 20 log10
    return v >= 255.0f ? 255 : static_cast<uint8_t>(v + 0.5f);
}

// G.711 mu-law of a 16-bit sample.
inline uint8_t muLaw(int16_t sample) {
    const int kBias = 0x84;
    const int kClip = 32635;
    int s = sample;
    const uint8_t sign = s < 0 ? 0x80 : 0x00;
    if (s < 0) {
        s = -s;
    }
    if (s > kClip) {
        s = kClip;
    }
    s += kBias;
    int exponent = 7;
    for (int mask = 0x4000; (s & mask) == 0 && exponent > 0; mask >>= 1) {
        --exponent;
    }
    const int mantissa = (s >> (exponent + 3)) & 0x0F;
    return static_cast<uint8_t>(~(sign | (exponent << 4) | mantissa));
}

// Base64 of `len` bytes into `out` (4 * ceil(len / 3) chars and a NUL). Returns the chars written.
inline size_t base64(const uint8_t* in, size_t len, char* out) {
    static const char kAlphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t o = 0;
    for (size_t i = 0; i < len; i += 3) {
        const uint32_t b0 = in[i];
        const uint32_t b1 = i + 1 < len ? in[i + 1] : 0;
        const uint32_t b2 = i + 2 < len ? in[i + 2] : 0;
        const uint32_t v = (b0 << 16) | (b1 << 8) | b2;
        out[o++] = kAlphabet[(v >> 18) & 63];
        out[o++] = kAlphabet[(v >> 12) & 63];
        out[o++] = i + 1 < len ? kAlphabet[(v >> 6) & 63] : '=';
        out[o++] = i + 2 < len ? kAlphabet[v & 63] : '=';
    }
    out[o] = '\0';
    return o;
}

class LevelTrace {
public:
    // `ring` and `held` hold 2 * windows bytes each (broadband, tone per window), kept by the caller while running.
    void begin(uint8_t* ring, uint8_t* held, size_t windows, uint32_t sampleRateHz, uint32_t windowMs, float toneHz) {
        _ring = ring;
        _held = held;
        _cap = windows;
        _rate = sampleRateHz;
        _windowSamples = sampleRateHz * windowMs / 1000U;
        if (_windowSamples == 0) {
            _windowSamples = 1;
        }
        _windowMs = windowMs;
        setTone(toneHz);
        _head = 0;
        _count = 0;
        _heldCount = 0;
        resetWindow();
    }

    void setTone(float hz) {
        _toneHz = hz;
        _coeff = 2.0f * cosf(2.0f * 3.14159265f * hz / static_cast<float>(_rate > 0 ? _rate : 1));
        resetWindow();
    }

    bool running() const { return _ring != nullptr; }
    void end() {
        _ring = nullptr;
        _held = nullptr;
        _cap = 0;
        _count = 0;
        _heldCount = 0;
    }

    // One sample of the 24-bit stream (the I2S block's canonical int32).
    void push(int32_t sample) {
        if (_ring == nullptr) {
            return;
        }
        const float x = static_cast<float>(sample);
        _sumSq += x * x;
        const float s = x + _coeff * _s1 - _s2;
        _s2 = _s1;
        _s1 = s;
        if (++_n < _windowSamples) {
            return;
        }
        const float n = static_cast<float>(_n);
        const float rms = sqrtf(_sumSq / n);
        float power = _s1 * _s1 + _s2 * _s2 - _coeff * _s1 * _s2;
        if (power < 0.0f) {
            power = 0.0f;
        }
        const float tone = 2.0f * sqrtf(power) / n;  // the sine's amplitude at the tone
        _ring[2 * _head] = halfDb(rms * 1.41421356f);  // as a sine's amplitude, comparable with the tone
        _ring[2 * _head + 1] = halfDb(tone);
        _head = (_head + 1) % _cap;
        if (_count < _cap) {
            ++_count;
        }
        resetWindow();
    }

    // Freezes the last `windows` windows (all when 0 or more than there are), oldest first. Returns how many.
    size_t hold(size_t windows) {
        if (_ring == nullptr) {
            return 0;
        }
        const size_t n = (windows == 0 || windows > _count) ? _count : windows;
        const size_t start = (_head + _cap - n) % _cap;
        for (size_t i = 0; i < n; ++i) {
            const size_t k = (start + i) % _cap;
            _held[2 * i] = _ring[2 * k];
            _held[2 * i + 1] = _ring[2 * k + 1];
        }
        _heldCount = n;
        return n;
    }

    size_t heldCount() const { return _heldCount; }
    // 0 = broadband, 1 = tone.
    uint8_t held(size_t window, int field) const { return _held[2 * window + (field ? 1 : 0)]; }
    uint32_t windowMs() const { return _windowMs; }
    float toneHz() const { return _toneHz; }

private:
    void resetWindow() {
        _n = 0;
        _sumSq = 0.0f;
        _s1 = 0.0f;
        _s2 = 0.0f;
    }

    uint8_t* _ring = nullptr;
    uint8_t* _held = nullptr;
    size_t _cap = 0;
    size_t _head = 0;
    size_t _count = 0;
    size_t _heldCount = 0;
    uint32_t _rate = 16000;
    uint32_t _windowSamples = 128;
    uint32_t _windowMs = 8;
    float _toneHz = 0.0f;
    float _coeff = 0.0f;
    uint32_t _n = 0;
    float _sumSq = 0.0f;
    float _s1 = 0.0f;
    float _s2 = 0.0f;
};

class ClipRecorder {
public:
    // Records the next `samples` samples into `store` (one byte each, kept by the caller until end()).
    void begin(uint8_t* store, size_t samples) {
        _buf = store;
        _cap = samples;
        _len = 0;
        _peak = 0;
    }
    void end() {
        _buf = nullptr;
        _cap = 0;
        _len = 0;
    }

    bool active() const { return _buf != nullptr; }
    bool recording() const { return _buf != nullptr && _len < _cap; }
    size_t length() const { return _len; }
    size_t capacity() const { return _cap; }
    // The largest |sample| so far, 16-bit scale: a clip near 32767 is clipped.
    int32_t peak() const { return _peak; }

    void push(int32_t sample24) {
        if (!recording()) {
            return;
        }
        int32_t s = sample24 >> 8;
        if (s > 32767) {
            s = 32767;
        } else if (s < -32768) {
            s = -32768;
        }
        const int32_t a = s < 0 ? -s : s;
        if (a > _peak) {
            _peak = a;
        }
        _buf[_len++] = muLaw(static_cast<int16_t>(s));
    }

    // Base64 of the recorded bytes [offset, offset + count) into `out` (4 * ceil(count / 3) + 1 chars). Returns the
    // bytes taken (fewer at the end, 0 past it).
    size_t read(size_t offset, size_t count, char* out) const {
        out[0] = '\0';
        if (_buf == nullptr || offset >= _len) {
            return 0;
        }
        if (count > _len - offset) {
            count = _len - offset;
        }
        base64(_buf + offset, count, out);
        return count;
    }

private:
    uint8_t* _buf = nullptr;
    size_t _cap = 0;
    size_t _len = 0;
    int32_t _peak = 0;
};

}  // namespace room_capture
