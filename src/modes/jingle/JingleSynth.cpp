#include "JingleSynth.h"

#include <Arduino.h>
#include <math.h>
#include <stdlib.h>

#include "../../app/RuntimeDefaults.h"

namespace {
constexpr size_t kBlockFrames = static_cast<size_t>(I2S_DMA_BUF_LEN);
constexpr uint32_t kWriteTimeoutMs = 50;
constexpr uint32_t kIdleRetryMs = 10;
constexpr uint32_t kTaskStackBytes = 4096;
constexpr UBaseType_t kTaskPriority = 5;
constexpr BaseType_t kTaskCore = 0;  // as the Node's writer: the Arduino loop runs on core 1
constexpr float kFullScale = 2147483647.0f;
constexpr uint32_t kReleaseMs = 12;  // long enough not to click, short next to the gap that closes a note
constexpr size_t kSineBits = 10;
constexpr size_t kSineSize = 1u << kSineBits;
float gSine[kSineSize];
bool gSineBuilt = false;
}  // namespace

JingleSynth::JingleSynth(AudioSourceI2S& port)
    : _port(port) {}

bool JingleSynth::begin() {
    if (!gSineBuilt) {
        for (size_t i = 0; i < kSineSize; ++i) {
            gSine[i] = sinf(6.28318530718f * static_cast<float>(i) / static_cast<float>(kSineSize));
        }
        gSineBuilt = true;
    }
    if (_port.sampleRateHz() > 0) {
        _sampleRateHz = _port.sampleRateHz();
    }
    _shape = &jingle::instrumentShape(0);
    if (!_drumsReady) {
        bool ok = true;
        for (uint8_t code = jingle::kDrumKick; code < jingle::kDrumCount; ++code) {
            const size_t want = static_cast<size_t>(jingle::drumLengthMs(code) * _sampleRateHz / 1000U);
            int16_t* buf = static_cast<int16_t*>(malloc(want * sizeof(int16_t)));
            if (buf == nullptr) {
                ok = false;
                continue;
            }
            _drumClip[code] = buf;
            _drumCount[code] = jingle::renderDrum(code, buf, want, _sampleRateHz);
        }
        _drumsReady = ok;
    }
    if (_task == nullptr) {
        TaskHandle_t task = nullptr;
        xTaskCreatePinnedToCore(&JingleSynth::taskEntry, "jingle_synth", kTaskStackBytes, this, kTaskPriority, &task,
                                kTaskCore);
        _task = task;
    }
    return _drumsReady;
}

void JingleSynth::noteOn(uint32_t hz, uint8_t instrument) {
    portENTER_CRITICAL(&_mux);
    _reqHz = hz;
    _reqInstrument = instrument;
    _reqOn = true;
    ++_reqNoteSerial;
    portEXIT_CRITICAL(&_mux);
}

void JingleSynth::noteOff() {
    portENTER_CRITICAL(&_mux);
    _reqOn = false;
    ++_reqNoteSerial;
    portEXIT_CRITICAL(&_mux);
}

void JingleSynth::drum(uint8_t code) {
    if (!jingle::isDrum(code)) {
        return;
    }
    portENTER_CRITICAL(&_mux);
    _reqDrum = code;
    _reqStopDrum = false;
    ++_reqDrumSerial;
    portEXIT_CRITICAL(&_mux);
}

void JingleSynth::stopAll() {
    portENTER_CRITICAL(&_mux);
    _reqOn = false;
    ++_reqNoteSerial;
    _reqStopDrum = true;
    ++_reqDrumSerial;
    portEXIT_CRITICAL(&_mux);
}

void JingleSynth::taskEntry(void* self) {
    static_cast<JingleSynth*>(self)->run();
}

void JingleSynth::run() {
    int32_t frames[kBlockFrames * 2];
    for (;;) {
        renderBlock(frames, kBlockFrames);
        size_t written = 0;
        if (!_port.writeTx(frames, sizeof(frames), written, kWriteTimeoutMs)) {
            vTaskDelay(pdMS_TO_TICKS(kIdleRetryMs));  // port not installed yet: drop the block, retry shortly
        }
    }
}

void JingleSynth::renderBlock(int32_t* frames, size_t frameCount) {
    // Take what the caller asked for since the last block.
    portENTER_CRITICAL(&_mux);
    const uint32_t noteSerial = _reqNoteSerial;
    const bool on = _reqOn;
    const uint32_t hz = _reqHz;
    const uint8_t instrument = _reqInstrument;
    const uint32_t drumSerial = _reqDrumSerial;
    const uint8_t drumCode = _reqDrum;
    const bool stopDrum = _reqStopDrum;
    portEXIT_CRITICAL(&_mux);

    const uint32_t releaseSamples = _sampleRateHz * kReleaseMs / 1000U;
    if (noteSerial != _noteSerial) {
        _noteSerial = noteSerial;
        if (on) {
            _shape = &jingle::instrumentShape(instrument);
            _step = static_cast<uint32_t>((static_cast<uint64_t>(hz) << 32) / _sampleRateHz);
            _harmonics = jingle::harmonicsBelowNyquist(hz, _sampleRateHz);
            _norm = jingle::harmonicNorm(*_shape, _harmonics);
            _on = true;
            _onSamples = 0;
            _releaseLeft = 0;
            // The phase restarts only from silence: a note that follows a still-ringing one keeps the waveform
            // continuous, which is what keeps the change from clicking.
            if (_level <= 0.0f) {
                _phase = 0;
            }
        } else if (_on) {
            _on = false;
            _releaseFrom = _level;
            _releaseLeft = releaseSamples;
        }
    }
    if (drumSerial != _drumSerial) {
        _drumSerial = drumSerial;
        if (stopDrum || !_drumsReady || !jingle::isDrum(drumCode)) {
            _clip = nullptr;
        } else {
            _clip = _drumClip[drumCode];
            _clipCount = _drumCount[drumCode];
            _clipPos = 0;
        }
    }

    // The envelope at the block's end; the samples interpolate from _level to it.
    float endLevel = 0.0f;
    if (_on) {
        const uint32_t endMs = (_onSamples + frameCount) * 1000U / _sampleRateHz;
        endLevel = jingle::envelopeAt(*_shape, endMs);
    } else if (_releaseLeft > 0) {
        const uint32_t left = _releaseLeft > frameCount ? _releaseLeft - frameCount : 0;
        endLevel = _releaseFrom * static_cast<float>(left) / static_cast<float>(releaseSamples);
        _releaseLeft = left;
    }
    const float startLevel = _level;
    const float levelStep = (endLevel - startLevel) / static_cast<float>(frameCount);
    const float amplitude = runtime::kDefaultI2sToneAmplitude * _volume;
    const bool sounding = startLevel > 0.0f || endLevel > 0.0f;

    for (size_t i = 0; i < frameCount; ++i) {
        float s = 0.0f;
        if (sounding) {
            const float level = startLevel + levelStep * static_cast<float>(i);
            float wave = 0.0f;
            for (size_t k = 0; k < _harmonics; ++k) {
                const float a = _shape->harmonic[k];
                if (a != 0.0f) {
                    wave += a * gSine[(_phase * static_cast<uint32_t>(k + 1)) >> (32 - kSineBits)];
                }
            }
            s = wave * _norm * level;
            _phase += _step;
        }
        if (_clip != nullptr) {
            s += static_cast<float>(_clip[_clipPos]) / 32768.0f;
            if (++_clipPos >= _clipCount) {
                _clip = nullptr;
            }
        }
        float f = s * amplitude;
        f = f > 0.999f ? 0.999f : (f < -0.999f ? -0.999f : f);
        const int32_t value = static_cast<int32_t>(f * kFullScale);
        frames[2 * i] = value;
        frames[2 * i + 1] = value;
    }
    _level = endLevel;
    if (_on) {
        _onSamples += frameCount;
    }
    if (!sounding) {
        _phase = 0;
    }
}
