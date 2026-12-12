#include "EchoApp.h"

#include <Arduino.h>
#include <esp_heap_caps.h>
#include <string.h>

#include <new>

#include "../../app/BoardConfig.h"
#include "../../app/BuildInfo.h"
#include "../../app/FirmwareOta.h"
#include "../../app/NodeRoster.h"
#include "../../app/SerialOut.h"
#include "../../app/TextParse.h"
#include "../../app/TimeBase.h"
#include "../../audio/AudioPcm.h"
#include "../../audio/ClipShape.h"
#include "../../detection/inspection/VerdictProjection.h"
#include "../../net/RemoteCommandPolicy.h"

using text_parse::equalsIgnoreCase;
using text_parse::startsWithWordIgnoreCase;

namespace {

// The Node's loop bound (ResonantNodeApp.cpp, kMaxSamplesPerLoop) scaled to the rate: one pass drains at most
// ~8 ms of audio, the length of the DMA queue at 16 kHz, so the console and the radio still get their turn.
constexpr uint32_t kMaxDrainMs = 8;
constexpr uint32_t kToneMaxMs = 10000;

uint32_t largestFreeBlock() {
    return static_cast<uint32_t>(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
}

// The echo room's Behavior (roadmap-echo.md ECHO-001 item 3): no idle call, a first clap answered with 3 / 4, a short
// rest at the top of a small level, the answer after 350 ms (the clip's 270 ms after the onset recorded by then) plus a
// little jitter. Own-emit suppression covers the replay and a tail for the room's ring-down.
}  // namespace

BehaviorGateConfig EchoApp::echoBehavior() const {
    BehaviorGateConfig b;
    b.idleEnabled = false;
    b.waitAfterHeardMs = _gate.waitMs;
    b.refractoryAfterEmitMs = _gate.refractoryMs;
    b.behaviorSuppressSelfChirpMs = 100;
    b.detectionSuppressTailMsOwnEmit = _gate.tailMs;
    b.levelMax = _gate.levelMax > 0 ? _gate.levelMax : 1;
    b.startChancePct = _gate.startChancePct;
    b.plateauPct = _gate.plateauPct;
    b.levelDecayMs = _gate.levelDecayMs;
    b.restMs = _gate.restMs;
    b.answerJitterMs = _gate.jitterMs;
    b.baseGlide = false;
    return b;
}

EchoApp::EchoApp()
    : _i2sPort(runtime::kDefaultAudioI2SSckPin, runtime::kDefaultAudioI2SWsPin, runtime::kDefaultAudioI2SDataPin,
               static_cast<int>(runtime::kDefaultAudioI2SSampleRateHz),
               static_cast<int>(runtime::kDefaultAudioI2SBitsPerSample), runtime::kDefaultAudioI2SDataOutPin),
      _toneOutput(_i2sPort) {}

void EchoApp::begin() {
    printBuildIdentity(serialOut(), kWhispernet ? "whisper" : "echo");
    const roster::Entry* me = roster::find(ESP.getEfuseMac());
    _nodeName = me != nullptr ? me->name : "unknown";

    const uint32_t heapBeforeRing = largestFreeBlock();
    bool whisperReady = false;
    if (kWhispernet) {
        // Before the radio takes its heap: the line is one 96 KB block at 24 kHz.
        whisperReady = _whisper.begin(runtime::kDefaultAudioI2SSampleRateHz, ESP.getEfuseMac());
    } else {
        allocateEchoBuffers();
    }
    _i2sPort.begin();
    if (kWhispernet) {
        // Whispernet writes the port in lockstep with its reads (DuplexStream, myspec 7.3): no writer task.
        if (whisperReady && _duplex.begin(3072)) {  // 3072 frames: the ~1,180-frame delay, the canceller's window, room
            _whisper.attachDuplex(_duplex);
        }
    } else {
        _toneOutput.begin();
        _chirpOutput.begin();
    }
    _follower.setShift(EnvelopeFollower::shiftForRate(_i2sPort.sampleRateHz()));  // ~1.3 ms at any rate
    _behavior.resetState();
    configureEcho();
    if (LIGHT_PIN >= 0 && _light.begin(LIGHT_PIN, LIGHT_PIXELS, LIGHT_MAX_MA)) {
        serialOut().println("ECHO light ok");
    }
    configureParams();  // echo.* / whisper.* / light.*: stored values over the defaults
    const bool netUp = _net.begin();
    _netGateway.begin();

    serialOut().print("ECHO boot node=");
    serialOut().print(_nodeName);
    serialOut().print(" rate_hz=");
    serialOut().print(_i2sPort.sampleRateHz());
    serialOut().print(" dma_bufs=");
    serialOut().print(I2S_DMA_BUF_COUNT);
    serialOut().print(" dma_len=");
    serialOut().print(I2S_DMA_BUF_LEN);
    serialOut().print(" ring_ms=");
    serialOut().print(_ring.capacity() > 0 ? ECHO_RING_MS : 0);
    serialOut().print(" ring_bytes=");
    serialOut().print(static_cast<unsigned long>(_ring.capacity() * sizeof(int16_t)));
    serialOut().print(" clip_bytes=");
    serialOut().print(static_cast<unsigned long>(_clipCapacity * sizeof(int16_t)));
    serialOut().print(" largest_block_before_ring=");
    serialOut().print(heapBeforeRing);
    serialOut().print(" whisper_bytes=");
    serialOut().print(static_cast<unsigned long>(kWhispernet ? _whisper.bytes() : 0));
    serialOut().print(" delay_ms=");
    serialOut().print(kWhispernet ? _whisper.values().delayMs : 0);
    serialOut().print(" net_started=");
    serialOut().print(netUp ? 1 : 0);
    serialOut().print(" channel=");
    serialOut().println(NET_CHANNEL);
    if (kWhispernet ? !whisperReady : (_ring.capacity() == 0 || _clipCapacity == 0)) {
        serialOut().println(kWhispernet ? "ECHO ERR whisper_alloc_failed" : "ECHO ERR ring_or_clip_alloc_failed");
    }
    resetLoad();
    _nextLogMs = timebase::nowMs() + _logEveryMs;
}

void EchoApp::update() {
    const uint32_t passStartUs = micros();
    pollAudio();
    pollUsb();
    pollNet();
    recService(timebase::nowMs());

    const unsigned long now = timebase::nowMs();
    runBehavior(now);
    updateLight(now);
    if (_toneOn && static_cast<long>(now - _toneOffAtMs) >= 0) {
        _toneOutput.toneOff();
        _toneOn = false;
    }
    if (_logEveryMs > 0 && static_cast<long>(now - _nextLogMs) >= 0 && !_recActive) {
        printStatus();
        _nextLogMs = now + _logEveryMs;
    }
    if (kWhispernet && _whisper.calibrationDue(now)) {
        _whisper.dumpCalibration();
        _runtime.restartAfterInputGap();
    }
    if (kWhispernet && _whisper.recordingDue(now)) {
        _whisper.dumpRecording();  // stalls the loop for the print: the audio after it starts clean
        _runtime.restartAfterInputGap();
    }
    ota::confirmRunningImage(serialOut(), _net.started());

    const uint32_t passUs = micros() - passStartUs;
    ++_load.passes;
    _load.passUsSum += passUs;
    if (passUs > _load.passUsMax) {
        _load.passUsMax = passUs;
    }
}

// The light, 50 updates a second (EchoLight): a frame equal to the last, or one still going out, is not sent.
void EchoApp::updateLight(unsigned long now) {
    if (!_light.ready() || now - _lightLastMs < 20UL) {
        return;
    }
    _lightLastMs = now;
    if (_replayLit) {
        // The clip's stretch that played since the last tick, by the clock: the replay starts with the request.
        const uint64_t rate = _i2sPort.sampleRateHz();
        const size_t to = static_cast<size_t>(static_cast<uint64_t>(now - _replayStartMs) * rate / 1000U);
        const float played = EchoLight::clipPeak(_clip.get(), _clipCount, _replayLitTo, to, _gate.gain);
        _lightPlayedPeak = played > _lightPlayedPeak ? played : _lightPlayedPeak;
        _replayLitTo = to;
        _replayLit = to < _clipCount;
    }
    const EchoLight::Hsb c = _lightFx.update(now, _lightPlayedPeak);
    _lightPlayedPeak = 0.0f;
    _light.showHsb(c.hueDeg, c.sat, c.bright);
}

// The per-sample path both modes will run: rectify, smooth, store. Timed per block.
void EchoApp::pollAudio() {
    const size_t maxSamples = static_cast<size_t>(_i2sPort.sampleRateHz()) * kMaxDrainMs / 1000U;
    size_t processed = 0;
    AudioBlock block;
    while (processed < maxSamples && _i2sPort.readBlock(block)) {
        // The mic as it heard, before any cancelling. From the first frame on: the ring holds ~128 ms, the PC's baud
        // switch takes 400 ms, and samples taken before it overflowed the ring (0.3 s lost at the start, R1 2026-11-13).
        if (_recActive && static_cast<long>(timebase::nowMs() - _recFirstFrameMs) >= 0) {
            _rec.push(block.samples, block.sampleCount);
        }
        const uint32_t startUs = micros();
        // The ring's own index of this block's first sample: the clip is cut by it. Not block.startSampleIndex, which
        // also counts the DMA buffers the driver dropped (the ring never saw them; found on the desk 2026-10-31).
        const uint64_t ringIndex = _ring.written();
        const uint32_t blockMs = timebase::msFromUs64(block.approxStartUs64);
        if (kWhispernet) {
            _whisper.beginBlock(blockMs, block.approxStartUs64, block.startSampleIndex, block.sampleCount);
        }
        for (uint16_t i = 0; i < block.sampleCount; ++i) {
            // Whispernet hears the mic without its own replay (echo cancellation), everything after it too.
            const int32_t s = kWhispernet ? _whisper.cancel(block.samples[i]) : block.samples[i];
            _follower.push(kWhispernet ? _whisper.forLevel(s) : s);  // Whispernet: the whisper band with level_band
            if (kWhispernet) {
                _whisper.pushSample(static_cast<int16_t>(s >> 8));  // 24-bit canonical PCM to int16, D later out
            } else {
                _ring.push(static_cast<int16_t>(s >> 8));  // 24-bit canonical PCM to int16
            }
        }
        if (kWhispernet) {
            // As many frames out as came in: the speaker stays a fixed number of frames behind the mic.
            _duplex.writeBlock(block.startSampleIndex, _whisper.blockOutput(), _whisper.blockOutputCount());
            int32_t peak = 0;
            const int16_t* out = _whisper.blockOutput();
            for (size_t i = 0; i < _whisper.blockOutputCount(); ++i) {
                const int32_t a = out[i] < 0 ? -static_cast<int32_t>(out[i]) : out[i];
                peak = a > peak ? a : peak;
            }
            const float played = static_cast<float>(peak) * _whisper.values().gain / 32767.0f;  // as the amp gets it
            _lightPlayedPeak = played > _lightPlayedPeak ? played : _lightPlayedPeak;
        }
        if (_follower.value() > _envelopePeak) {
            _envelopePeak = _follower.value();
        }
        if (kWhispernet) {
            _whisper.endBlock(_runtime, _follower.strength(), blockMs);
        }
        detectBlock(block, ringIndex, blockMs);
        takeClip();
        const uint32_t blockUs = micros() - startUs;
        if (blockUs > _load.blockUsMax) {
            _load.blockUsMax = blockUs;
        }
        processed += block.sampleCount;
        _load.samples += block.sampleCount;
    }
}

// The mode's params (ECHO-003): registered, the defaults captured, the stored values loaded, then applied. After
// configureEcho (the fields hold the firmware defaults) and before the radio.
void EchoApp::configureParams() {
    _params.registry().addUInt32(param::ParamId::Node_RadioLog, param::ModuleId::Node, "node.radio_log", &_radioLog, 0U,
                                 20U);
    // The light's first guesses per mode, set in the room by eye: the echo room warm and steady, Whispernet cool
    // and dim until it plays.
    EchoLight::Values& lv = _lightFx.values();
    lv.maxMa = LIGHT_DEFAULT_MA;
    lv.hue = kWhispernet ? 200U : 35U;
    lv.satPct = kWhispernet ? 60U : 70U;
    lv.glowPct = kWhispernet ? 15U : 30U;
    _lightFx.describeParams(_params.registry());
    if (kWhispernet) {
        _whisper.describeParams(_params.registry());
    } else {
        param::ParamRegistry& r = _params.registry();
        r.addFloat(param::ParamId::Echo_Onset, param::ModuleId::Detection, "echo.onset", &_gate.chain.onset, 0.0f,
                   32767.0f);
        r.addFloat(param::ParamId::Echo_Release, param::ModuleId::Detection, "echo.release", &_gate.chain.release, 0.0f,
                   32767.0f);
        r.addFloat(param::ParamId::Echo_Floor, param::ModuleId::Detection, "echo.floor", &_gate.chain.floor, 0.0f,
                   32767.0f);
        r.addFloat(param::ParamId::Echo_MinPeak, param::ModuleId::Detection, "echo.min_peak", &_gate.chain.minPeak,
                   0.0f, 32767.0f);
        r.addUInt32(param::ParamId::Echo_AttackMs, param::ModuleId::Detection, "echo.attack_ms",
                    &_gate.chain.maxAttackMs, 1U, 200U);
        r.addUInt32(param::ParamId::Echo_PreMs, param::ModuleId::Output, "echo.pre_ms", &_gate.preMs, 0U, ECHO_CLIP_MS);
        r.addUInt32(param::ParamId::Echo_PostMs, param::ModuleId::Output, "echo.post_ms", &_gate.postMs, 0U,
                    ECHO_CLIP_MS);
        r.addUInt32(param::ParamId::Echo_DampingPct, param::ModuleId::Output, "echo.damping_pct", &_gate.dampingPct, 0U,
                    100U);
        r.addUInt32(param::ParamId::Echo_FadeMs, param::ModuleId::Output, "echo.fade_ms", &_gate.fadeMs, 0U,
                    ECHO_CLIP_MS);
        r.addFloat(param::ParamId::Echo_Gain, param::ModuleId::Output, "echo.gain", &_gate.gain, 0.0f, 512.0f);
        r.addBool(param::ParamId::Echo_Enabled, param::ModuleId::Output, "echo.enabled", &_gate.enabled);
        r.addUInt32(param::ParamId::Echo_LevelMax, param::ModuleId::Behavior, "echo.chain_length", &_gate.levelMax, 1U,
                    50U);
        r.addUInt32(param::ParamId::Echo_StartChancePct, param::ModuleId::Behavior, "echo.start_chance_pct",
                    &_gate.startChancePct, 0U, 100U);
        r.addUInt32(param::ParamId::Echo_PlateauPct, param::ModuleId::Behavior, "echo.plateau_pct", &_gate.plateauPct,
                    1U, 100U);
        r.addUInt32(param::ParamId::Echo_LevelDecayMs, param::ModuleId::Behavior, "echo.level_fall_ms",
                    &_gate.levelDecayMs, 0U, 60000U);
        r.addUInt32(param::ParamId::Echo_RestMs, param::ModuleId::Behavior, "echo.rest_ms", &_gate.restMs, 0U, 60000U);
        r.addUInt32(param::ParamId::Echo_WaitMs, param::ModuleId::Behavior, "echo.wait_after_heard_ms", &_gate.waitMs,
                    0U, 10000U);
        r.addUInt32(param::ParamId::Echo_JitterMs, param::ModuleId::Behavior, "echo.answer_spread_ms", &_gate.jitterMs,
                    0U, 10000U);
        r.addUInt32(param::ParamId::Echo_TailMs, param::ModuleId::Behavior, "echo.after_own_tail_ms", &_gate.tailMs, 0U,
                    3000U);
        r.addUInt32(param::ParamId::Echo_RefractoryMs, param::ModuleId::Behavior, "echo.after_own_no_answer_ms",
                    &_gate.refractoryMs, 0U, 10000U);
    }
    _params.captureDefaults();
    _params.printRefusedAdds(serialOut());
    _params.loadStored(serialOut());
    applyParams();
}

// What a PARAM or GATE write changed, into the running mode.
void EchoApp::applyParams() {
    _netGateway.setLogMirror(_nodeName, _radioLog);
    const uint32_t maxMa = _lightFx.values().maxMa;
    _light.setCapMa(static_cast<uint16_t>(maxMa > 0xFFFFU ? 0xFFFFU : maxMa));
    if (kWhispernet) {
        _whisper.applyValues(_runtime, _behavior);
        return;
    }
    if (_gate.levelMax == 0) {
        _gate.levelMax = 1;  // Behavior draws below it
    }
    if (_gate.preMs + _gate.postMs > ECHO_CLIP_MS) {
        _gate.postMs = _gate.preMs < ECHO_CLIP_MS ? ECHO_CLIP_MS - _gate.preMs : 0;  // what the clip buffer holds
    }
    configureEcho();
}

// echo.* / whisper.* with the NVS store; a write applies the mode.
void EchoApp::handleParamCommand(const char* line) {
    const param::ParamCommandResult result = _params.handleCommand(line, serialOut());
    if (result.effect != param::ParamCommandEffect::None) {
        applyParams();
    }
}

bool EchoApp::allocateEchoBuffers() {
    _ring.begin(static_cast<size_t>(runtime::kDefaultAudioI2SSampleRateHz) * ECHO_RING_MS / 1000U);
    _clipCapacity = static_cast<size_t>(runtime::kDefaultAudioI2SSampleRateHz) * ECHO_CLIP_MS / 1000U;
    _clip.reset(new (std::nothrow) int16_t[_clipCapacity]);
    if (!_clip) {
        _clipCapacity = 0;
    }
    _clipWanted = false;
    _clipReady = false;
    return _ring.capacity() > 0 && _clipCapacity > 0;
}

void EchoApp::configureEcho() {
    if (kWhispernet) {
        _whisper.configure(_runtime, _behavior);
        return;
    }
    detection::ScalarTransientConfig d;
    detection::InspectionPlan plan;
    detection::makeClapChain(_gate.chain, d, plan);
    _runtime.configure(d, plan);
    _behavior.configure(echoBehavior());
}

// One DMA block into the detection chain (EnvelopeRuntime); paused while the own replay sounds and for its tail
// (Behavior's own-emit suppression). Each judged occurrence goes to handleResult.
void EchoApp::detectBlock(const AudioBlock& block, uint64_t ringIndex, uint32_t blockMs) {
    _lastBlockIndex = ringIndex;
    _lastBlockMs = blockMs;
    if (_detectionPaused) {
        return;
    }
    if (kWhispernet) {
        // Not listening to the own replay: detection paused while it plays, restarted clean after.
        const bool deaf = _whisper.inputSuppressed(blockMs);
        if (deaf && !_whisperDeaf) {
            _whisper.suppressNow();
        } else if (!deaf && _whisperDeaf) {
            _runtime.restartAfterInputGap();
        }
        _whisperDeaf = deaf;
        _whisper.noteDeaf(deaf, blockMs);
        if (deaf) {
            return;
        }
    }
    _runtime.onBlock(_follower.strength(), block.approxStartUs64, blockMs);
    detection::EnvelopeRuntime::Result result;
    while (_runtime.popResult(result)) {
        if (kWhispernet) {
            _whisper.handleResult(result, _behavior, timebase::nowMs());
            continue;
        }
        ++_echo.occurrences;
        handleResult(result);
    }
    if (kWhispernet) {
        _whisper.afterBlock(_runtime, blockMs);
    }
}

// A judged occurrence: counted, handed to Behavior; a clap Behavior takes marks its clip to be copied.
void EchoApp::handleResult(const detection::EnvelopeRuntime::Result& result) {
    const detection::OccurrenceVerdict& verdict = result.verdict;
    if (verdict.valid) {
        ++_echo.claps;
    } else {
        ++_echo.slow;
    }
    // The onset's ring index, from the newest block's index and time (the clip is cut around it).
    const uint64_t rate = _i2sPort.sampleRateHz();
    const uint32_t backMs = _lastBlockMs - static_cast<uint32_t>(result.inspected.occurrence.startMs);
    const uint64_t back = static_cast<uint64_t>(backMs) * rate / 1000U;
    const uint64_t onset = _lastBlockIndex > back ? _lastBlockIndex - back : 0;
    ResonantBehavior::BehaviorDecision decision = ResonantBehavior::BehaviorDecision::None;
    if (_gate.enabled) {
        decision = _behavior.handleOccurrenceVerdict(verdict, timebase::nowMs());
        if (decision == ResonantBehavior::BehaviorDecision::ConsumedPattern) {
            _clipOnset = onset;
            _clipWanted = true;
            _clipReady = false;
        }
    }
    if (!verdict.valid) {
        return;  // counted; not printed (music made ~800 rejects in 7 min on the desk, and their lines cost the loop)
    }
    const detection::OccurrenceAttack& a = result.inspected.occurrence.attack;
    serialOut().print("ECHO clap valid=");
    serialOut().print(verdict.valid ? 1 : 0);
    serialOut().print(" attack_ms=");
    if (a.measured) {
        serialOut().print(a.riseMs);
    } else {
        serialOut().print("na");
    }
    serialOut().print(" strength=");
    serialOut().print(static_cast<unsigned long>(verdict.primaryStrength));
    serialOut().print(" duration_ms=");
    serialOut().print(verdict.primaryDurationMs);
    serialOut().print(" decision=");
    serialOut().println(ResonantBehavior::behaviorDecisionName(decision));
}

// Behavior's clock, the replay's end, and detection resuming clean after the own sound.
void EchoApp::runBehavior(unsigned long now) {
    if (kWhispernet) {
        // Suppression off: detection keeps running while the node plays (it hears its own replay as a phrase).
        _behavior.update(now);
        _whisper.runBehavior(_behavior, now);
        return;
    }
    const bool paused = _behavior.ownEmitDetectionSuppressed(now);
    if (_detectionPaused && !paused) {
        _runtime
            .restartAfterInputGap();  // an occurrence cut by the replay is dropped, as the Node drops one at its restart
    }
    _detectionPaused = paused;
    if (_soundOutput.update() & SoundOutput::kEventFinished) {
        _behavior.notifyChirpFinished(now);
    }
    _behavior.update(now);
    if (!_soundOutput.busy() && _behavior.shouldStartChirp()) {
        startReplay(now);
    }
}

// The clap's clip, preMs before its onset to postMs after, copied once the ring holds all of it.
void EchoApp::takeClip() {
    if (!_clipWanted || !_clip) {
        return;
    }
    const uint64_t rate = _i2sPort.sampleRateHz();
    const uint64_t pre = rate * _gate.preMs / 1000U;
    uint64_t count = rate * (_gate.preMs + _gate.postMs) / 1000U;
    if (count > _clipCapacity) {
        count = _clipCapacity;
    }
    const uint64_t from = _clipOnset > pre ? _clipOnset - pre : 0;
    if (_ring.written() < from + count) {
        return;  // the tail is not recorded yet
    }
    _clipWanted = false;
    _clipReady = _ring.copy(from, static_cast<size_t>(count), _clip.get());
    _clipCount = _clipReady ? static_cast<size_t>(count) : 0;
    if (_clipReady) {
        clipshape::shape(_clip.get(), _clipCount, static_cast<uint32_t>(rate), _gate.dampingPct, _gate.fadeMs);
    }
}

// The answer: the clap as it was heard.
void EchoApp::startReplay(unsigned long now) {
    const uint64_t rate = _i2sPort.sampleRateHz();
    OutputRequest request;
    request.kind = OutputRequest::Kind::Clip;
    request.clipSamples = _clip.get();
    request.clipCount = _clipCount;
    request.clipMs = static_cast<unsigned long>(static_cast<uint64_t>(_clipCount) * 1000U / (rate > 0 ? rate : 1));
    request.clipGain = _gate.gain;
    const bool cut = _clipReady;
    _clipReady = false;
    if (!cut || !_soundOutput.start(request)) {
        // Behavior asked; close its request so it leaves Chirping.
        if (!cut) {
            ++_echo.clipMissing;
        }
        _behavior.notifyChirpStarted(now, 0);
        _behavior.notifyChirpFinished(now);
        serialOut().println(cut ? "ECHO replay rejected" : "ECHO replay clip_missing");
        return;
    }
    ++_echo.replays;
    _replayStartMs = now;
    _replayLitTo = 0;
    _replayLit = true;
    _behavior.notifyChirpStarted(now, request.clipMs);
    serialOut().print("ECHO replay onset_index=");
    serialOut().print(static_cast<unsigned long long>(_clipOnset));
    serialOut().print(" ms=");
    serialOut().print(request.clipMs);
    serialOut().print(" gain=");
    serialOut().println(_gate.gain, 2);
}

// ECHO GATE [onset=S16] [release=S16] [floor=S16] [attack=MS] [pre=MS] [post=MS] [gain=X] [on=0|1]: live values for the
// desk (not saved); prints them either way.
void EchoApp::handleGateCommand(const char* line) {
    const char* rest = text_parse::rest(line, "ECHO GATE");
    struct FloatKey {
        const char* key;
        float* field;
    } floats[] = {{"onset=", &_gate.chain.onset},
                  {"release=", &_gate.chain.release},
                  {"floor=", &_gate.chain.floor},
                  {"gain=", &_gate.gain},
                  {"peak=", &_gate.chain.minPeak}};
    char value[16] = {};
    for (const FloatKey& k : floats) {
        float v = 0.0f;
        if (text_parse::keyValue(rest, k.key, value, sizeof(value)) && text_parse::parseFiniteFloat(value, v) &&
            v >= 0.0f) {
            *k.field = v;
        }
    }
    struct UintKey {
        const char* key;
        uint32_t* field;
    } uints[] = {{"attack=", &_gate.chain.maxAttackMs},
                 {"pre=", &_gate.preMs},
                 {"post=", &_gate.postMs},
                 {"levelmax=", &_gate.levelMax},
                 {"start=", &_gate.startChancePct},
                 {"plateau=", &_gate.plateauPct},
                 {"decay=", &_gate.levelDecayMs},
                 {"rest=", &_gate.restMs},
                 {"wait=", &_gate.waitMs},
                 {"jitter=", &_gate.jitterMs}};
    for (const UintKey& k : uints) {
        uint32_t v = 0;
        if (text_parse::keyValue(rest, k.key, value, sizeof(value)) && text_parse::parseUnsigned(value, v)) {
            *k.field = v;
        }
    }
    if (text_parse::keyValue(rest, "on=", value, sizeof(value))) {
        _gate.enabled = value[0] != '0';
    }
    applyParams();
    serialOut().print("ECHO gate onset=");
    serialOut().print(_gate.chain.onset, 0);
    serialOut().print(" release=");
    serialOut().print(_gate.chain.release, 0);
    serialOut().print(" floor=");
    serialOut().print(_gate.chain.floor, 0);
    serialOut().print(" peak=");
    serialOut().print(_gate.chain.minPeak, 0);
    serialOut().print(" attack_ms=");
    serialOut().print(_gate.chain.maxAttackMs);
    serialOut().print(" pre_ms=");
    serialOut().print(_gate.preMs);
    serialOut().print(" post_ms=");
    serialOut().print(_gate.postMs);
    serialOut().print(" gain=");
    serialOut().print(_gate.gain, 2);
    serialOut().print(" levelmax=");
    serialOut().print(_gate.levelMax);
    serialOut().print(" start=");
    serialOut().print(_gate.startChancePct);
    serialOut().print(" plateau=");
    serialOut().print(_gate.plateauPct);
    serialOut().print(" decay=");
    serialOut().print(_gate.levelDecayMs);
    serialOut().print(" rest=");
    serialOut().print(_gate.restMs);
    serialOut().print(" wait=");
    serialOut().print(_gate.waitMs);
    serialOut().print(" jitter=");
    serialOut().print(_gate.jitterMs);
    serialOut().print(" on=");
    serialOut().println(_gate.enabled ? 1 : 0);
}

void EchoApp::pollUsb() {
    serial_line::pollLines(Serial, _usbLine, serialOut(),
                           "ERR line_too_long max=", [this](const char* line) { handleLine(line); });
}

// The receive side of the radio: a NET command from a USB Node runs here as if typed, its output goes back as the
// reply. One frame per pass and only with room in the UART ring, as on the Node (ResonantNodeNet.cpp).
void EchoApp::pollNet() {
    if (!_net.started()) {
        return;
    }
    _net.service(timebase::nowMs());
    NodeNet::Received received;
    if (Serial.availableForWrite() <= 4096 || !_net.poll(received)) {
        return;
    }
    const net::Frame& f = received.frame;
    if (f.type == net::FrameType::Log) {
        _netGateway.handleLogFrame(f);  // a board in echo mode on USB prints the others' lines too
        return;
    }
    if (f.type == net::FrameType::Reply || !net::targetMatches(f.target, _nodeName)) {
        return;
    }
    NetGateway::ReplyScope reply(_netGateway, received.mac, f.seq, _nodeName);
    if (equalsIgnoreCase(f.text, "NET PING")) {
        printNetStatus();
    } else if (startsWithWordIgnoreCase(f.text, "OTA") || startsWithWordIgnoreCase(f.text, "ECHO") ||
               startsWithWordIgnoreCase(f.text, "WHISPER") || startsWithWordIgnoreCase(f.text, "PARAM")) {
        handleLine(f.text);
    } else {
        serialOut().println("NET ERR not_in_echo (OTA, ECHO STATUS, NET PING)");
    }
    ++_net.stats().commandsRun;
}

void EchoApp::handleLine(const char* line) {
    if (equalsIgnoreCase(line, "ECHO STATUS") || equalsIgnoreCase(line, "STATUS")) {
        printStatus();
    } else if (equalsIgnoreCase(line, "ECHO RESET")) {
        resetLoad();
        serialOut().println("ECHO reset");
    } else if (startsWithWordIgnoreCase(line, "ECHO GATE")) {
        handleGateCommand(line);
    } else if (kWhispernet && startsWithWordIgnoreCase(line, "WHISPER GATE")) {
        _whisper.handleGateCommand(line, _runtime, _behavior);
    } else if (kWhispernet && equalsIgnoreCase(line, "WHISPER AEC CAL")) {
        _whisper.armCalibration();
        serialOut().println("WHISPER cal: 0.4 s of noise, the dump 0.25 s in");
    } else if (kWhispernet && startsWithWordIgnoreCase(line, "WHISPER AEC NOISE")) {
        uint32_t ms = 0;
        if (text_parse::parseUnsigned(text_parse::rest(line, "WHISPER AEC NOISE"), ms)) {
            _whisper.playNoise(ms);
        }
        serialOut().print("WHISPER noise ms=");
        serialOut().println(ms);
    } else if (kWhispernet && startsWithWordIgnoreCase(line, "WHISPER REC")) {
        _whisper.handleRecCommand(line);
    } else if (kWhispernet && equalsIgnoreCase(line, "WHISPER STATUS")) {
        _whisper.printStatus();
    } else if (startsWithWordIgnoreCase(line, "PARAM")) {
        handleParamCommand(line);
    } else if (startsWithWordIgnoreCase(line, "ECHO LOG")) {
        handleLogCommand(line);
    } else if (startsWithWordIgnoreCase(line, "REC")) {
        handleRecCommand(line);
    } else if (startsWithWordIgnoreCase(line, "TONE")) {
        handleToneCommand(line);
    } else if (startsWithWordIgnoreCase(line, "OTA")) {
        handleOtaCommand(line);
    } else if (equalsIgnoreCase(line, "NET STATUS") || equalsIgnoreCase(line, "NET PING")) {
        printNetStatus();
    } else if (equalsIgnoreCase(line, "HELP")) {
        printHelp();
    } else {
        serialOut().println("ECHO ERR unknown_command (HELP)");
    }
}

// REC <secs>: the mic, framed (LongRecorder), over the USB cable at 921600 baud (115200 carries a fifth of 24 kHz 16-bit).
// The line "REC start" goes out at the old baud, then the port switches; the stream ends with a "REC end" line at the
// new baud and the port returns. The stream is the raw mic (no cancelling), so run the node with its own playback off.
// Status lines pause meanwhile; a line that still goes out (a radio command) shows as a bad frame the tool skips.
void EchoApp::handleRecCommand(const char* line) {
    const char* rest = text_parse::rest(line, "REC");
    if (equalsIgnoreCase(rest, "STOP")) {
        if (_recActive) {
            _rec.stop();
        } else {
            serialOut().println("REC ERR not_recording");
        }
        return;
    }
    uint32_t secs = 0;
    if (!text_parse::parseUnsigned(rest, secs) || secs < 1 || secs > 600) {
        serialOut().println("REC ERR usage=REC <secs 1..600>|STOP");
        return;
    }
    if (_recActive) {
        serialOut().println("REC ERR busy");
        return;
    }
    // The largest ring that fits: the port at 921600 drains twice what the mic fills at 24 kHz, so the ring only bridges
    // the loop's pauses (2.5 ms at most, ~120 bytes); 4 KB is ~85 ms. Whispernet's heap holds no 12 KB block with the
    // line and the radio up (7.9 KB largest on R1, 2026-11-13).
    constexpr size_t kRingSizes[] = {12288, 8192, 6144, 4096};
    size_t ringBytes = 0;
    for (const size_t bytes : kRingSizes) {
        _recBuf = static_cast<uint8_t*>(heap_caps_malloc(bytes, MALLOC_CAP_8BIT));
        if (_recBuf != nullptr) {
            ringBytes = bytes;
            break;
        }
    }
    if (_recBuf == nullptr) {
        serialOut().println("REC ERR no_heap");
        return;
    }
    const uint32_t rate = _i2sPort.sampleRateHz();
    _rec.begin(_recBuf, ringBytes, static_cast<uint64_t>(secs) * rate);
    serialOut().print("REC start ring_bytes=");
    serialOut().print(static_cast<unsigned long>(ringBytes));
    serialOut().print(" rate=");
    serialOut().print(rate);
    serialOut().print(" bits=16 secs=");
    serialOut().print(secs);
    serialOut().println(" baud=921600");
    serialOutFlush();
    Serial.flush();  // the line leaves at the old baud
    Serial.updateBaudRate(921600);
    const unsigned long now = timebase::nowMs();
    _recFirstFrameMs = now + 400;
    _recLastWriteMs = now;
    _recActive = true;
}

// The ring to the port without ever blocking the audio loop: only what the port's buffer takes now.
void EchoApp::recService(unsigned long now) {
    if (!_recActive || static_cast<long>(now - _recFirstFrameMs) < 0) {
        return;
    }
    for (;;) {
        const size_t room = static_cast<size_t>(Serial.availableForWrite());
        size_t contiguous = 0;
        const uint8_t* p = _rec.peek(contiguous);
        const size_t n = contiguous < room ? contiguous : room;
        if (n == 0) {
            break;
        }
        Serial.write(p, n);
        _rec.consume(n);
        _recLastWriteMs = now;
    }
    // Done: drained, or the cable took nothing for 3 s after the last sample (the PC went away).
    const bool stalled = _rec.complete() && static_cast<long>(now - _recLastWriteMs) > 3000;
    if (_rec.drained() || stalled) {
        Serial.print("\nREC end samples=");
        Serial.print(static_cast<unsigned long>(_rec.position()));
        Serial.print(" dropped=");
        Serial.print(static_cast<unsigned long>(_rec.droppedSamples()));
        Serial.print("\n");
        Serial.flush();
        Serial.updateBaudRate(115200);
        heap_caps_free(_recBuf);
        _recBuf = nullptr;
        _recActive = false;
    }
}

// TONE <hz> <ms>: the writer task at the echo rate, for the load numbers and an ear check of the amp.
void EchoApp::handleToneCommand(const char* line) {
    if (kWhispernet) {
        serialOut().println("ECHO ERR no_tone_in_whisper (the port streams the delay line)");
        return;
    }
    const char* rest = text_parse::rest(line, "TONE");
    char hzText[12] = {};
    size_t n = 0;
    while (rest[n] != '\0' && rest[n] != ' ' && n < sizeof(hzText) - 1) {
        hzText[n] = rest[n];
        ++n;
    }
    const char* msText = rest + n;
    while (*msText == ' ') {
        ++msText;
    }
    uint32_t hz = 0;
    uint32_t ms = 0;
    if (!text_parse::parseUnsigned(hzText, hz) || !text_parse::parseUnsigned(msText, ms) || hz < 100 ||
        hz >= _i2sPort.sampleRateHz() / 2 || ms == 0 || ms > kToneMaxMs) {
        serialOut().println("ECHO ERR usage=TONE <hz 100..rate/2> <ms 1..10000>");
        return;
    }
    _toneOutput.setToneHz(hz);
    _toneOutput.toneOn();
    _toneOn = true;
    _toneOffAtMs = timebase::nowMs() + ms;
    serialOut().print("ECHO tone hz=");
    serialOut().print(hz);
    serialOut().print(" ms=");
    serialOut().println(ms);
}

void EchoApp::handleOtaCommand(const char* line) {
    // As on the Node (ResonantNodeCommands.cpp): silence, send what the outbox holds before WiFi takes the radio off
    // its channel, pull and reboot; on failure the radio goes back to its channel.
    _toneOutput.toneOff();
    _toneOn = false;
    const unsigned long now = timebase::nowMs();
    if (kWhispernet) {
        _whisper.closeEmission(_behavior, now);
        _whisper.release();
    } else {
        // A replay that sounds is closed as the Node closes its emission (review 12.0 H1), and the ring and the
        // clip (77 KB at 24 kHz) are freed as Whispernet frees its line: with them held the download stalled at a
        // 16 KB largest block on the desk (2026-11-01; review 2026-11-05 M3).
        if (_soundOutput.busy()) {
            _soundOutput.stop();
            _behavior.notifyChirpFinished(now);
        }
        _soundOutput.stop();
        _ring.end();
        _clip.reset();
        _clipCapacity = 0;
        _clipWanted = false;
        _clipReady = false;
    }
    serialOut().print("ECHO ota largest_block=");
    serialOut().println(largestFreeBlock());
    if (_net.started()) {
        _net.flush(1500);
    }
    ota::runCommand(line, serialOut());
    // The update failed: back to listening. The pull leaves the heap too fragmented for the ring and clip (77 KB) or
    // the delay line (E1 and E5 on 2026-11-07: the board answered, but its echo room was gone), so a board that cannot
    // get them back restarts and boots with its stored params.
    const bool back = kWhispernet ? _whisper.resume() : allocateEchoBuffers();
    if (_net.started()) {
        _net.restoreChannel();
    }
    if (!back) {
        serialOut().println(kWhispernet ? "ECHO ERR whisper_alloc_failed, restarting"
                                        : "ECHO ERR ring_or_clip_alloc_failed, restarting");
        if (_net.started()) {
            _net.flush(1500);
        }
        serialOut().flush();
        ESP.restart();
    }
}

// ECHO LOG <s>: the status line every s seconds, 0 = only on ECHO STATUS.
void EchoApp::handleLogCommand(const char* line) {
    const char* value = text_parse::rest(line, "ECHO LOG");
    uint32_t seconds = 0;
    if (!text_parse::parseUnsigned(value, seconds) || seconds > 3600) {
        serialOut().println("ECHO ERR usage=ECHO LOG <seconds 0..3600>");
        return;
    }
    _logEveryMs = seconds * 1000UL;
    _nextLogMs = timebase::nowMs() + _logEveryMs;
    serialOut().print("ECHO log every_s=");
    serialOut().println(seconds);
}

// One line, the go / no-go numbers: dropped DMA buffers since ECHO RESET (or boot), the loop's pass time, the
// per-block path, the samples read against the time (a rate below the nominal one means lost audio), the heap.
void EchoApp::printStatus() {
    const AudioSourceStats& st = _i2sPort.stats();
    const unsigned long elapsedMs = timebase::nowMs() - _load.startMs;
    serialOut().print("ECHO status node=");
    serialOut().print(_nodeName);
    serialOut().print(" uptime_s=");
    serialOut().print(timebase::nowMs() / 1000UL);
    serialOut().print(" window_s=");
    serialOut().print(elapsedMs / 1000UL);
    serialOut().print(" rate_hz=");
    serialOut().print(_i2sPort.sampleRateHz());
    serialOut().print(" measured_mhz=");
    serialOut().print(st.sampleClockRateMilliHz);
    serialOut().print(" samples=");
    serialOut().print(static_cast<unsigned long long>(_load.samples));
    serialOut().print(" dropped_bufs=");
    serialOut().print(st.droppedDmaBuffers - _load.droppedAtStart);
    serialOut().print(" dropped_total=");
    serialOut().print(st.droppedDmaBuffers);
    serialOut().print(" passes=");
    serialOut().print(_load.passes);
    serialOut().print(" pass_us_mean=");
    serialOut().print(_load.passes > 0 ? static_cast<unsigned long>(_load.passUsSum / _load.passes) : 0UL);
    serialOut().print(" pass_us_max=");
    serialOut().print(_load.passUsMax);
    serialOut().print(" block_us_max=");
    serialOut().print(_load.blockUsMax);
    serialOut().print(" env_peak=");
    serialOut().print(_envelopePeak);
    serialOut().print(" tone=");
    serialOut().print(_toneOn ? 1 : 0);
    serialOut().print(" free_heap=");
    serialOut().print(static_cast<unsigned long>(ESP.getFreeHeap()));
    serialOut().print(" largest_block=");
    serialOut().print(largestFreeBlock());
    serialOut().print(" net_rx=");
    serialOut().print(_net.stats().rxFrames);
    serialOut().print(" net_tx=");
    serialOut().print(_net.stats().txFrames);
    serialOut().print(" level=");
    serialOut().print(static_cast<unsigned long>(_follower.strength()));
    serialOut().print(" occurrences=");
    serialOut().print(_echo.occurrences);
    serialOut().print(" claps=");
    serialOut().print(_echo.claps);
    serialOut().print(" slow=");
    serialOut().print(_echo.slow);
    serialOut().print(" replays=");
    serialOut().print(_echo.replays);
    serialOut().print(" clip_missing=");
    serialOut().print(_echo.clipMissing);
    serialOut().print(" behavior=");
    serialOut().print(_behavior.stateName());
    serialOut().print(" level_auto=");
    serialOut().println(_behavior.level(timebase::nowMs()));
    _envelopePeak = 0;
    if (kWhispernet) {
        _whisper.printStatus();
    }
}

void EchoApp::printNetStatus() {
    const NodeNet::Stats& st = _net.stats();
    serialOut().print("NET node=");
    serialOut().print(_nodeName);
    serialOut().print(" role=echo started=");
    serialOut().print(_net.started() ? 1 : 0);
    serialOut().print(" build=");
    serialOut().print(BUILD_GIT_SHA);
    serialOut().print(" uptime_s=");
    serialOut().print(timebase::nowMs() / 1000UL);
    serialOut().print(" rx=");
    serialOut().print(st.rxFrames);
    serialOut().print(" tx=");
    serialOut().print(st.txFrames);
    serialOut().print(" commands=");
    serialOut().print(st.commandsRun);
    serialOut().print(" log=");
    serialOut().print(_radioLog);
    serialOut().print(" log_sent=");
    serialOut().print(_netGateway.logSent());
    serialOut().print(" log_dropped=");
    serialOut().println(_netGateway.logDropped());
}

void EchoApp::printHelp() {
    serialOut().println("ECHO CMD: ECHO STATUS (also STATUS)");
    serialOut().println("ECHO CMD: ECHO RESET (the load counters)");
    serialOut().println("ECHO CMD: ECHO LOG <seconds> (status every n s, 0 = off)");
    serialOut().println(
        "ECHO CMD: ECHO GATE [onset=] [release=] [floor=] [peak=] [attack=MS] [pre=MS] [post=MS] [gain=] [on=0|1]");
    serialOut().println(
        "ECHO CMD:   Behavior: [levelmax=] [start=] [plateau=] [decay=MS] [rest=MS] [wait=MS] [jitter=MS]");
    if (kWhispernet) {
        serialOut().println("ECHO CMD: WHISPER STATUS");
        serialOut().println(
            "ECHO CMD: WHISPER REC <n>|now (record around the next n passing phrases / the last 1.5 s)");
        serialOut().println(
            "ECHO CMD: WHISPER GATE [onset=] [release=] [floor=] [loud=] [mod=] [flatmin=] [flat=] [delay=MS 400..2000] [gain=] "
            "[on=0|1]");
    }
    serialOut().println(kWhispernet ? "ECHO CMD: PARAM LIST|GET|SET|DUMP|SAVE|LOAD|RESET (whisper.*)"
                                    : "ECHO CMD: PARAM LIST|GET|SET|DUMP|SAVE|LOAD|RESET (echo.*)");
    serialOut().println(
        "ECHO CMD: REC <secs 1..600>|STOP (the mic as framed PCM at 921600 baud; tools/bench/longrec.py)");
    serialOut().println("ECHO CMD: TONE <hz> <ms>");
    serialOut().println("ECHO CMD: OTA url=... token=...");
    serialOut().println("ECHO CMD: NET STATUS");
    serialOut().println("ECHO radio: NET <name|*> OTA ... / ECHO STATUS / NET PING from a USB Node");
}

void EchoApp::resetLoad() {
    _load = Load{};
    _load.droppedAtStart = _i2sPort.stats().droppedDmaBuffers;
    _load.startMs = timebase::nowMs();
}
