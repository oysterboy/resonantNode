#include "ResonantNodeApp.h"
#include "../../app/FirmwareOta.h"
#include <Arduino.h>

#include <esp_system.h>

#include "../../app/RuntimeDefaults.h"
#include "../../app/TimingUtils.h"
#include "../../app/BuildInfo.h"
#include "../../app/NodeRoster.h"
#include "../../detection/features/FrequencyMeasurementPacketBuilder.h"
#include "../../detection/HopGapContract.h"
#include "../../detection/inspection/InspectionNames.h"
#include "../../detection/evaluation/VerdictNames.h"
#include <ParamRegistry.h>
#include "../../app/ParamIds.h"
#include "../../app/TimeBase.h"
#include "../../app/SerialOut.h"
#include "../../selftest/AudioSelfTest.h"
#include "ResonantNodeInternal.h"

/*
Node

Owns orchestration for the Resonant node.

Responsibilities:
- wire hardware sources and outputs
- feed audio into occurrence and detection layers
- pass OccurrenceVerdict objects into ResonantBehavior
- start and finish chirps when behavior requests them
- manage startup baseline state for the I2S path
- handle serial commands, logging, and summary reporting

Does NOT:
- implement the behavior state machine
- classify patterns
- generate waveforms
- own detector thresholds or inspection rules (DetectionProfile, live detection.* params)

File structure:
- local helpers and constants
- constructors
- lifecycle
- baseline / startup
- main update loop
- logging and summary helpers
Split by role: configuration in ResonantNodeParams.cpp, command dispatch
in ResonantNodeCommands.cpp, the radio transport in ResonantNodeNet.cpp, diagnostics in
ResonantNodeStatus.cpp + ResonantNodeSelfTest.cpp; shared helpers in ResonantNodeInternal.h.
*/

namespace {
constexpr int kMaxSamplesPerLoop = 512;


}


// RB PROFILE detail prints the stream in CamelCase (detection::featureStreamName is snake_case).
static const char* streamDisplayName(detection::FeatureStreamId stream) {
    switch (stream) {
        case detection::FeatureStreamId::AmpMagnitude:
            return "AmpMagnitude";
        case detection::FeatureStreamId::AmpEnvelope:
            return "AmpEnvelope";
        case detection::FeatureStreamId::FrequencyTarget:
            return "FrequencyTarget";
        case detection::FeatureStreamId::FrequencyContrast:
            return "FrequencyContrast";
        case detection::FeatureStreamId::SpectralFlatness:
            return "SpectralFlatness";
        case detection::FeatureStreamId::Unknown:
        default:
            return "Unknown";
    }
}

BehaviorGateConfig makeTonalPulseBehaviorProfile() {
    return shippedNodeBehavior();
}

const char* detectionProfileKindName(detection::DetectionProfileKind kind) {
    return detection::detectionProfileName(kind);
}

void printProfileComposition(const detection::DetectionProfile& profile) {
    serialOut().print(" emitters=");
    serialOut().print(detection::detectorSelectionName(profile.detectorSelection));
    serialOut().print(" inspectionPlan=");
    serialOut().print(detection::inspectionPlanName(profile.inspectionPlan));
    serialOut().print(" fieldStateConfig=");
    serialOut().print(profile.fieldStateConfig.occurrenceWindowMs);
    serialOut().print("/");
    serialOut().print(profile.fieldStateConfig.patternWindowMs);
}

static void printDetectionProfileDetails(const detection::DetectionProfile& profile) {
    serialOut().println("RB PROFILE detail");
    serialOut().print("  kind=");
    serialOut().println(detection::detectionProfileName(profile.kind));
    serialOut().print("  detectorSelection=");
    serialOut().println(detection::detectorSelectionName(profile.detectorSelection));
    serialOut().print("  inspectionPlan=");
    serialOut().println(detection::inspectionPlanName(profile.inspectionPlan));
    if (profile.detectorSelection == detection::DetectorSelection::ScalarTransient) {
        serialOut().print("  scalarTransient.observedStream=");
        serialOut().println(streamDisplayName(profile.scalarTransient.observedStream));
        serialOut().print("  scalarTransient.onsetDetectionThreshold=");
        serialOut().println(profile.scalarTransient.onsetDetectionThreshold, 1);
        serialOut().print("  scalarTransient.onsetReleaseThreshold=");
        serialOut().println(profile.scalarTransient.onsetReleaseThreshold, 1);
        serialOut().print("  scalarTransient.cooldownAfterOnsetMs=");
        serialOut().println(profile.scalarTransient.cooldownAfterOnsetMs);
        serialOut().print("  scalarTransient.minTransientDurationMs=");
        serialOut().println(profile.scalarTransient.minTransientDurationMs);
        serialOut().print("  scalarTransient.maxTransientDurationMs=");
        serialOut().println(profile.scalarTransient.maxTransientDurationMs);
        serialOut().print("  scalarTransient.releaseDebounceMs=");
        serialOut().println(profile.scalarTransient.releaseDebounceMs);
        serialOut().print("  scalarTransient.minTransientPeakStrength=");
        serialOut().println(profile.scalarTransient.minTransientPeakStrength, 1);
    }
    for (size_t i = 0; i < profile.inspectionPlan.count; ++i) {
        const auto& module = profile.inspectionPlan.modules[i];
        serialOut().print("  inspectionPlan.module[");
        serialOut().print(static_cast<unsigned int>(i));
        serialOut().print("].kind=");
        serialOut().print(module.kind == detection::InspectionModuleKind::MagnitudeFeatureStrength
                              ? "MagnitudeFeatureStrength"
                              : module.kind == detection::InspectionModuleKind::BinShape ? "BinShape"
                                                                                         : "None");
        serialOut().print(" label=");
        serialOut().print(detection::inspectionTargetName(module.target));
        if (module.kind == detection::InspectionModuleKind::MagnitudeFeatureStrength) {
            serialOut().print(" stream=");
            serialOut().print(streamDisplayName(module.magnitude.stream));
            serialOut().print(" windowPreMs=");
            serialOut().print(module.magnitude.windowPreMs);
            serialOut().print(" windowPostMs=");
            serialOut().println(module.magnitude.windowPostMs);
        } else {
            serialOut().println();
        }
    }
    const detection::InspectionModuleConfig* supportRequirement =
        detection::firstEnabledRequirement(profile.inspectionPlan);
    const bool supportRequired = supportRequirement != nullptr;
    serialOut().print("  verdict.has_requirement=");
    serialOut().println(supportRequired ? 1 : 0);
    serialOut().print("  verdict.required_label=");
    serialOut().println(supportRequired ? detection::inspectionTargetName(supportRequirement->target) : "none");
    serialOut().print("  fieldState.occurrenceWindowMs=");
    serialOut().println(profile.fieldStateConfig.occurrenceWindowMs);
    serialOut().print("  fieldState.patternWindowMs=");
    serialOut().println(profile.fieldStateConfig.patternWindowMs);
    serialOut().print("  fieldState.busyOccurrenceCountThreshold=");
    serialOut().println(profile.fieldStateConfig.busyOccurrenceCountThreshold);
    serialOut().print("  fieldState.denseOccurrenceCountThreshold=");
    serialOut().println(profile.fieldStateConfig.denseOccurrenceCountThreshold);
    serialOut().print("  fieldState.quietOccurrenceCountThreshold=");
    serialOut().println(profile.fieldStateConfig.quietOccurrenceCountThreshold);
}

static void printBehaviorRuntimeDetails(const BehaviorStatus& behavior) {
    serialOut().println("RB behavior");
    serialOut().print("  idleEnabled=");
    serialOut().println(behavior.config.idleEnabled ? 1 : 0);
    serialOut().print("  waitAfterHeardMs=");
    serialOut().println(behavior.config.waitAfterHeardMs);
    serialOut().print("  refractoryAfterEmitMs=");
    serialOut().println(behavior.config.refractoryAfterEmitMs);
    serialOut().print("  behaviorSuppressSelfChirpMs=");
    serialOut().println(behavior.config.behaviorSuppressSelfChirpMs);
    serialOut().print("  detectionSuppressTailMsOwnEmit=");
    serialOut().println(behavior.config.detectionSuppressTailMsOwnEmit);
    serialOut().print("  idleTimeoutMs=");
    serialOut().println(behavior.config.idleTimeoutMs);
    serialOut().print("  idleTimeVariationMs=");
    serialOut().println(behavior.config.idleTimeVariationMs);
    serialOut().print("  idleBlockedAfterHeardMs=");
    serialOut().println(behavior.config.idleBlockedAfterHeardMs);
    serialOut().print("  idleBlockedAfterOwnEmitMs=");
    serialOut().println(behavior.config.idleBlockedAfterOwnEmitMs);
}

static void printNodeBuildIdentity() {
    char nodeIdBuffer[17];
    const uint64_t nodeId = ESP.getEfuseMac();
    snprintf(nodeIdBuffer, sizeof(nodeIdBuffer), "0x%012llX", static_cast<unsigned long long>(nodeId));

    printBuildIdentity(serialOut(), "node");
    serialOut().print("RB node_id=");
    serialOut().println(nodeIdBuffer);
}

// --- constructors ---

Node::Node(int ledPin, int chirpPin, int chirpBtlPin)
    : _ledPin(ledPin),
      _i2sSource(runtime::kDefaultAudioI2SSckPin, runtime::kDefaultAudioI2SWsPin, runtime::kDefaultAudioI2SDataPin,
                 static_cast<int>(runtime::kDefaultAudioI2SSampleRateHz),
                 static_cast<int>(runtime::kDefaultAudioI2SBitsPerSample), runtime::kDefaultAudioI2SDataOutPin),
      _audioSource(_i2sSource),
      _audioSignal(_audioSource),
      _freqBandStream(),
#if defined(BOARD_PIEZO)
      _toneOutput(chirpPin),
      _toneOutputBTL(chirpPin, chirpBtlPin),
      _chirpOutput(chirpBtlPin >= 0 ? static_cast<ToneOutput&>(_toneOutputBTL)
                                    : static_cast<ToneOutput&>(_toneOutput)) {
}
#else
      _toneOutput(_i2sSource),
      _chirpOutput(_toneOutput) {
    (void)chirpPin;
    (void)chirpBtlPin;
}
#endif

// --- lifecycle ---

void Node::begin() {
    printNodeBuildIdentity();
    serialOut().println();

    randomSeed(esp_random() ^ timebase::nowMs());
    _events.begin(256);  // ~4 KB: at the busiest (~20 events a minute) half an hour back
    configureParameters();
    _audioSource.begin();
    _audioSignal.begin(false);
    _freqBandStream.resetState();
    _freqBandStream.setSampleRateHz(_audioSource.sampleRateHz());
    _freqBandStream.setTargetFrequencyHz(_chirpOutput.toneHz());
    _detection.resetState();
    applyActiveProfiles();
    // Per-node base bin for the hop train (BEH-005, BEH-009): from the roster (app/NodeRoster.h), else the MAC,
    // taken modulo the bases a train fits under (0..3 on the 8-bin band). The band is applied inside
    // applyActiveProfiles().
    {
        const size_t bases = _composer.maxBaseBin(trainGrid()) + 1;
        const roster::Entry* me = roster::find(ESP.getEfuseMac());
        uint32_t& rotation = _composer.values().hopRotation;
        if (me != nullptr) {
            rotation = static_cast<uint32_t>(me->hopRotation % bases);
        } else {
            rotation = static_cast<uint32_t>(ESP.getEfuseMac() % bases);
        }
        _nodeName = me != nullptr ? me->name : "unknown";
        serialOut().print("RB node name=");
        serialOut().print(_nodeName);
        serialOut().print(" rotation_source=");
        serialOut().println(me != nullptr ? "roster" : "mac");
    }
    // PAR-010 boot order: the fields hold the firmware defaults now (profile,
    // roster rotation), so capture them, then let valid stored values win
    // (decisions/2026-10-23-param-persistence-save-only.md) and apply once.
    _params.captureDefaults();
    _params.printRefusedAdds(serialOut());
    loadStoredParams();
    if (_params.changedFromDefault("output.hop_rotation")) {
        serialOut().print("RB node rotation_source=stored rotation=");
        serialOut().println(_composer.values().hopRotation);
    }
    // The radio comes up after the stored values, so node.radio_enabled saved
    // as 0 keeps it off (PAR-013).
    if (_switches.radioEnabled) {
        const bool up = _net.begin();
        serialOut().print("RB net started=");
        serialOut().print(up ? 1 : 0);
        serialOut().print(" channel=");
        serialOut().print(NET_CHANNEL);
        serialOut().print(" net_id=");
        serialOut().println(NET_ID);
        _netGateway.setLogMirror(_nodeName, _switches.radioLog);
    } else {
        serialOut().println("RB net started=0 reason=node.radio_enabled=0");
    }
    printSignalConfig();
    printHopGapCheck();
    printInspectionPlanCheck();
    _behavior.resetState();
    resetDetectionState();
    _audioSignal.resetStats();
    _audioSource.resetStats();
    _counters = NodeCounters{};
    // Boot: the mic warmup first (NodeBaseline::Config::micWarmupMs, the loop keeps running), then the floor is
    // rebased and the quiet gate starts (decisions/2026-10-26-node-boot-warmup-runs.md).
    _baseline.begin(timebase::nowMs());
    _rbLogMode = RbLogMode::Minimal;
    _rbLastWouldEmitHeardMs = 0;
    _rbLastWouldEmitDecision = ResonantBehavior::BehaviorDecision::None;
    _chirpOutput.begin();
    _led.begin(_ledPin);
    if (LIGHT_PIN >= 0) {
        const bool lightOk = _light.begin(LIGHT_PIN, LIGHT_PIXELS, LIGHT_MAX_MA);
        serialOut().print("RB light pin=");
        serialOut().print(LIGHT_PIN);
        serialOut().print(" pixels=");
        serialOut().print(LIGHT_PIXELS);
        serialOut().print(" cap_ma=");
        serialOut().print(LIGHT_MAX_MA);
        serialOut().println(lightOk ? " status=ok" : " status=failed");
        applyLightParams();  // a stored light.max_ma, now that the driver is up
    }
    _behavior.seedIdleSchedule(timebase::nowMs());
    _silentApplied = _switches.silent;
    if (_switches.silent) {
        serialOut().println("RB silent=1 (output.silent: listening, never sounding)");
    }
    _serialLine.reset();
    _netGateway.begin();
    _selfTest.begin();

    serialOut().print("RB PROFILE name=");
    serialOut().print(profileName());
    printProfileComposition(activeDetectionProfile());
    serialOut().println();
    printDetectionProfileDetails(activeDetectionProfile());
    serialOut().println();
    printBehaviorRuntimeDetails(_behavior.status(timebase::nowMs()));
    serialOut().println();
    serialOut().print("RB startup baseline=");
    serialOut().println(_baseline.stateName());
}

// Outputs go off: Behavior must not carry a HeardPattern (or a sounding
// chirp) across, or it answers seconds late once outputs return. Config
// (the behavior.* params) is kept; performRbRebase does the same plus the audio reset
// (issue #31 R2-3).
void Node::quiesceBehaviorForOutputsOff() {
    // Also an idle call waiting in its gap: stopping it keeps its train from starting later.
    if (_soundOutput.busy() || _chirpOutput.isActive()) {
        _soundOutput.stop();
        _lastOwnChirpEndMs = timebase::nowMs();
        _selfTest.noteChirpFinished(timebase::nowMs());
    }
    _behavior.resetState();
}

void Node::startRbQuietBaseline() {
    quiesceBehaviorForOutputsOff();
    _baseline.startListening(timebase::nowMs());
}

void Node::resetDetectionState() {
    _audioSignal.resetSignalState();
    _detection.resetState();
    // Detection config only: a rebase must not put live behavior.* values back
    // to the profile defaults (issue #31). Profile switches and boot apply
    // both through applyActiveProfiles().
    applyActiveDetectionProfile();
}

void Node::performRbRebase() {
    // Behavior's reset drops the own-emit suppression; a chirp left sounding
    // would then be heard and answered (issue #31). Its ring-down falls in
    // the post-rebase Settle, where verdicts don't reach Behavior.
    quiesceBehaviorForOutputsOff();
    if (!_audioSignal.rebase()) {
        serialOut().println("RB WARN rebase_timeout no_audio baseline_unchanged");
    }
    // quiesceBehaviorForOutputsOff already reset Behavior, so there is no second reset here (review 12.0 L11).
    resetDetectionState();
    _audioSignal.resetStats();
    _audioSource.resetStats();
    _counters = NodeCounters{};
}

// --- baseline / startup ---

bool Node::rbOutputsEnabled() const {
    if (_switches.silent) {
        return false;
    }
    return _baseline.outputsAllowed();
}

// output.silent changed (PARAM SET, LOAD, RESET, or a stored value at boot):
// stop a sounding emission and drop Behavior's state either way, so a pattern
// heard or a call queued before the change does not fire after it, and the
// idle call starts its schedule fresh.
void Node::applySilent() {
    if (_switches.silent == _silentApplied) {
        return;
    }
    _silentApplied = _switches.silent;
    quiesceBehaviorForOutputsOff();
    _behavior.seedIdleSchedule(timebase::nowMs());
    serialOut().print("RB silent=");
    serialOut().println(_switches.silent ? 1 : 0);
}

// The machine (NodeBaseline) says what happened this tick; the Node does the side effects and prints the RB lines.
void Node::updateRbBaselineState(unsigned long now) {
    const NodeBaseline::Tick tick = _baseline.update(now, static_cast<float>(_audioSignal.smoothedSignalMagnitude()));
    switch (tick.step) {
        case NodeBaseline::Step::None:
            break;

        case NodeBaseline::Step::WarmupDone: {
            // The warmed-up mic's floor (what begin(true) did with a blocking delay), then the quiet gate.
            const bool rebased = _audioSignal.rebase();
            serialOut().print("RB warmup done ms=");
            serialOut().print(tick.elapsedMs);
            serialOut().print(" rebase=");
            serialOut().print(rebased ? "ok" : "timeout");
            serialOut().print(" baseline=");
            serialOut().println(_audioSignal.baseline(), 1);
            startRbQuietBaseline();
        } break;

        case NodeBaseline::Step::WarmupWaiting:
            serialOut().print("RB warmup waiting ms=");
            serialOut().print(tick.elapsedMs);
            serialOut().print(" of ");
            serialOut().println(_baseline.config().micWarmupMs);
            break;

        case NodeBaseline::Step::QuietHeld:
            performRbRebase();
            _baseline.noteRebaseResult(NodeBaseline::RebaseResult::Done, timebase::nowMs());
            serialOut().print("RB rebase done quietMs=");
            serialOut().print(tick.elapsedMs);
            serialOut().print(" baseline=");
            serialOut().print(_audioSignal.baseline(), 1);
            serialOut().print(" smooth=");
            serialOut().println(_audioSignal.smoothedSignalMagnitude());
            break;

        case NodeBaseline::Step::RebaseWaiting:
            serialOut().print("RB rebase waiting smooth=");
            serialOut().print(tick.smooth, 1);
            serialOut().print(" quietMs=");
            serialOut().println(tick.elapsedMs);
            break;

        case NodeBaseline::Step::NoQuiet:
            _baseline.noteRebaseResult(NodeBaseline::RebaseResult::NoQuiet, timebase::nowMs());
            serialOut().print("RB rebase skipped reason=no_quiet smooth=");
            serialOut().println(tick.smooth, 1);
            break;

        case NodeBaseline::Step::Activated:
            serialOut().println("RB baseline active");
            break;
    }
}

// --- SELFTEST glue (NodeSelfTest runs the phases) ---

void Node::selfTestRequestChirp(void* ctx) {
    static_cast<Node*>(ctx)->_behavior.requestTestChirp();
}

void Node::selfTestCancelChirp(void* ctx) {
    static_cast<Node*>(ctx)->_behavior.cancelTestChirp();
}

void Node::updateSelfTest(unsigned long now) {
    NodeSelfTest::Inputs in;
    in.outputsEnabled = rbOutputsEnabled();
    in.silent = _switches.silent;
    in.chirpActive = _chirpOutput.isActive();
    in.lastOwnChirpEndMs = _lastOwnChirpEndMs;
    in.toneHz = _chirpOutput.toneHz();
    in.suppressTailMs = _behavior.config().detectionSuppressTailMsOwnEmit;
    if (_selfTest.update(now, in) == NodeSelfTest::Request::RunHardware) {
        runSelfTestHardware(now);
    }
}

// The blocking checks on the Node's audio source and tone output; NodeSelfTest
// prints quiet_boot from the baseline machine's results and counts the tally.
void Node::runSelfTestHardware(unsigned long now) {
    // Nothing of ours may sound while the mic floor is measured.
    if (_soundOutput.busy() || _chirpOutput.isActive()) {
        _soundOutput.stop();
        _behavior.notifyChirpFinished(now);
        _selfTest.noteChirpFinished(now);
    }

    selftest::Tally& tally = _selfTest.tally();
    const selftest::Result mic = selftest::runMicCheck(serialOut(), tally, _i2sSource);
    selftest::Result amp = selftest::Result::Skip;
    if (mic != selftest::Result::Pass) {
        selftest::skip(serialOut(), tally, "quiet_boot", "mic_failed");
        selftest::skip(serialOut(), tally, "amp", "mic_failed");
    } else {
        _selfTest.printQuietBoot(_audioSignal.baseline());
#if defined(BOARD_PIEZO)
        const char* path = "piezo";
#else
        const char* path = "i2s";
#endif
        amp = selftest::runAmpCheck(serialOut(), tally, _i2sSource, _chirpOutput.toneOutput(), _chirpOutput.toneHz(),
                                    path);
    }
    restoreAfterSelfTestHardware();
    _selfTest.hardwareDone(mic, amp, timebase::nowMs());
}

void Node::restoreAfterSelfTestHardware() {
    // The tone is off; put the output device back on the chirp frequency.
    _soundOutput.stop();
    // Several seconds of blocking checks: a HeardPattern from before them
    // must not fire after Settle (issue #31 R2-3). Config is kept.
    _behavior.resetState();
    _chirpOutput.setToneHz(_chirpOutput.toneHz());

    // The checks read several seconds of audio that never reached the
    // detection chain: restart it on fresh audio (same reset as a rebase,
    // without touching the AudioSignal baseline or the Behavior config), plus
    // a fresh band stream on the chirp tone the checks may have moved.
    resetDetectionState();
    _freqBandStream.resetState();
    _freqBandStream.setSampleRateHz(_audioSource.sampleRateHz());
    _freqBandStream.setTargetFrequencyHz(_chirpOutput.toneHz());

    _baseline.resettle(timebase::nowMs() + NodeSelfTest::kSettleAfterHardwareMs);
    serialOut().print("SELFTEST_RESTORE detection=reset baseline=");
    serialOut().println(_baseline.stateName());
}

// --- band and hop composition ---

void Node::applyBandParams() {
    if (_activeBehaviorProfile.bandPerNode) {
        // A band per node (decisions/2026-10-31-bands-per-node.md): Behavior's base is the position of this
        // node's window on behavior.band_range_*; the detector listens on that window only, detection.band_* aside.
        syncBaseBin();
        const NodeSignalComposer::BandGrid grid = trainGrid();
        const uint32_t steps =
            _composer.values().hopSteps < grid.bins ? _composer.values().hopSteps : static_cast<uint32_t>(grid.bins);
        if (steps > 0) {
            // On the node's own base note, which BEH-010 may put between two bins of the range, widened by
            // listenWidenBins() bins on each side.
            const uint32_t widen = listenWidenBins(steps);
            const uint32_t base = _behavior.baseHz();
            NetworkBand window;
            window.lowHz = base > widen * grid.spacingHz ? base - widen * grid.spacingHz : grid.spacingHz;
            window.highHz = base + (steps - 1 + widen) * grid.spacingHz;
            window.applyTo(_freqBandStream);
            return;
        }
    }
    _band.applyTo(_freqBandStream);  // an empty or inverted band means "single target at the chirp tone"
    syncBaseBin();
}

// Behavior's base bin follows the grid (band and hop steps decide how many bases fit) and is seeded from
// output.hop_rotation whenever that or the number of bases changes (boot: the roster, then a stored value; PARAM
// SET of the rotation, the band or the steps): a seed clamped on a narrower grid would otherwise stay clamped once
// the band widens (found on the bench 2026-10-30, a stored 5-bin band). Otherwise Behavior keeps moving it (BEH-009).
// Runs with applyBandParams(), every loop pass: a few compares.
void Node::syncBaseBin() {
    const NodeSignalComposer::BandGrid grid = trainGrid();
    const uint32_t bins = grid.bins > 0 ? static_cast<uint32_t>(_composer.maxBaseBin(grid) + 1) : 0U;
    uint32_t windowBins = 0;
    uint32_t step = grid.spacingHz;
    if (_activeBehaviorProfile.bandPerNode) {
        windowBins =
            _composer.values().hopSteps < grid.bins ? _composer.values().hopSteps : static_cast<uint32_t>(grid.bins);
        // BEH-010: positions behavior.base_step_hz apart over the same span (a bin = BEH-009's grid).
        const uint32_t s = _activeBehaviorProfile.baseStepHz;
        step = s > 0 && s < grid.spacingHz ? s : grid.spacingHz;
    }
    const uint32_t bases = bins > 0 ? (bins - 1) * grid.spacingHz / step + 1 : 0U;
    _behavior.setBaseGrid(grid.lowHz, step, bases, windowBins, grid.spacingHz, listenWidenBins(windowBins));
    // One train as a verdict reads it: the train plus the room tail the hop-gap contract allows (the 165 ms train
    // read up to 214 ms at 100 cm; the 75 ms glide ~82 ms on the desk, decisions/2026-11-05-short-glide-signal.md).
    // Behavior counts a merged chord in this unit (review 2026-11-05 M1).
    const detection::HopTrainShape shape = _composer.trainShape(_composer.values().hopSteps);
    _behavior.setHeardTrainMs(static_cast<uint32_t>(detection::hopTrainMs(shape) + detection::kHopRoomTailMarginMs));
    const uint32_t seed = _composer.values().hopRotation;
    if (!_baseSeeded || seed != _baseSeed || bases != _baseCount) {
        _behavior.seedBaseBin(seed);
        _baseSeed = seed;
        _baseCount = bases;
        _baseSeeded = true;
    }
}

// The window's widening (behavior.listen_widen_bins, BEH-010) with a band per node, held to what the bank holds next
// to the call's own bins.
uint32_t Node::listenWidenBins(uint32_t callBins) const {
    if (!_activeBehaviorProfile.bandPerNode || callBins == 0) {
        return 0;
    }
    const uint32_t room = callBins < FreqBandStream::kMaxBandBins
        ? static_cast<uint32_t>((FreqBandStream::kMaxBandBins - callBins) / 2)
        : 0U;
    const uint32_t widen = _activeBehaviorProfile.listenWidenBins;
    return widen < room ? widen : room;
}

// The grid the call is composed on: the train's grid moved to start on the base's note, so the call is base 0 of it
// (BEH-010 positions sit between the range's bins; on a bin grid this is the same train as base n of trainGrid()).
NodeSignalComposer::BandGrid Node::callGrid() const {
    NodeSignalComposer::BandGrid grid = trainGrid();
    if (_behavior.baseCount() > 0) {
        grid.lowHz = _behavior.baseHz();
    }
    return grid;
}

// The hop train's grid is the detector's (NodeSignalComposer::gridOf reads FreqBandStream as applied).
// Call after applyBandParams().
NodeSignalComposer::BandGrid Node::bandGrid() const {
    return NodeSignalComposer::gridOf(_freqBandStream);
}

// The grid the base moves on and the train is composed from: the detector's band, or with a band per node
// the whole range on the same bin spacing, so an answer composed right after a glide already sits on the new window
// before the detector follows it at the next applyBandParams().
NodeSignalComposer::BandGrid Node::trainGrid() const {
    if (!_activeBehaviorProfile.bandPerNode) {
        return bandGrid();
    }
    NodeSignalComposer::BandGrid grid;
    const BehaviorGateConfig& b = _activeBehaviorProfile;
    grid.lowHz = b.bandRangeLowHz;
    grid.spacingHz = static_cast<uint32_t>(runtime::kBandBinSpacingHz);
    grid.bins = b.bandRangeHighHz >= b.bandRangeLowHz ? (b.bandRangeHighHz - b.bandRangeLowHz) / grid.spacingHz + 1 : 0;
    return grid;
}

void Node::printHopShape(const OutputRequest& request) {
    if (!rbShouldLogDetail()) {
        return;
    }
    serialOut().print("RB emit shape=hop steps=");
    serialOut().print(static_cast<unsigned long>(request.hopSteps));
    serialOut().print(" pulse_ms=");
    serialOut().print(request.pulseMs);
    serialOut().print(" gap_ms=");
    serialOut().print(request.gapMs);
    serialOut().print(" order=");
    for (size_t k = 0; k < request.hopSteps; ++k) {
        if (k > 0) {
            serialOut().print(',');
        }
        serialOut().print(request.hopHz[k]);
    }
    serialOut().println();
}

void Node::configureI2SParameters() {
    // I2S/audio conditioning.
    _audioSignal.setSmoothingFactor(0.5f);
    _audioSignal.setBaselineUpdateFactor(0.005f);

    // Boot wiring: the chirp tone and the detector's single target start aligned;
    // applyBandParams() replaces the target with the band when detection.band_* is set.
    _chirpOutput.setToneHz(runtime::kDefaultChirpFrequencyHz);
    _freqBandStream.setTargetFrequencyHz(_chirpOutput.toneHz());
    _audioSignal.setBaselineTrackingQuietThreshold(20);
}

// --- main update loop ---

void Node::update() {
    const unsigned long now = timebase::nowMs();
    ota::confirmRunningImage(serialOut(), !_switches.radioEnabled || _net.started());
    const bool selfChirpSuppressed = _behavior.behaviorSuppressed(now);

    pollSerialCommands();
    pollNet();
    // The outputs-off gate (output.silent, the baseline machine) as Behavior's block reason: set here
    // for the verdicts of this tick's samples, again below after the baseline step.
    _behavior.setOutputsEnabled(rbOutputsEnabled());

    // Update input first, then detection, then behavior, so each layer sees the
    // latest state from the layer below it.
    int processedSamples = 0;
    bool sawI2SSample = false;
    bool sawPatternThisLoop = false;
    AudioBlock block;
    while (processedSamples < kMaxSamplesPerLoop && _i2sSource.readBlock(block)) {
        if (block.sampleCount == 0 || block.samples == nullptr) {
            break;
        }

        const uint32_t sampleRateHz =
            _audioSource.sampleRateHz() > 0 ? _audioSource.sampleRateHz() : runtime::kDefaultAudioI2SSampleRateHz;
        const uint32_t blockStartUs = micros();
        captureBlock(block.samples, block.sampleCount);  // the raw mic, own call included (RB TRACE, RB CLIP)
        for (uint16_t i = 0; i < block.sampleCount; ++i) {
            const uint64_t sampleTimeUs64 =
                block.approxStartUs64 + timebase::sampleOffsetUs(static_cast<uint32_t>(i), sampleRateHz);
            AudioSamplePacket audioSamplePacket;
            _audioSignal.update(static_cast<int>(block.samples[i]), sampleTimeUs64, audioSamplePacket,
                                block.overflowBeforeBlock);
            const bool ownEmitSuppressed = _behavior.ownEmitDetectionSuppressed(audioSamplePacket.timeMs);
            _lastSampleTimeMs = audioSamplePacket.timeMs;
            if (ownEmitSuppressed) {
                ++_suppressedSampleCount;
            }
            if (_detectionWasSuppressed && !ownEmitSuppressed) {
                // Detection resumes after the Node's own emission: no occurrence carries over the gap, and the own
                // ring-down cannot open one (review 14.1).
                _detection.restartAfterInputGap();
                _freqBandStream.resetState();  // no Goertzel window mixing pre-gap samples
            }
            _detectionWasSuppressed = ownEmitSuppressed;
            if (!ownEmitSuppressed) {
                _freqBandStream.observeCenteredSample(audioSamplePacket.baselineCorrectedValue,
                                                      audioSamplePacket.timeMs);
                processDetectionFrame(audioSamplePacket, now, selfChirpSuppressed, sawPatternThisLoop);
            }
        }
        sawI2SSample = true;
        // The per-sample path's cost (DET-020): RB STATUS audio.us_per_sample against the 62.5 us a sample allows.
        const uint32_t blockUs = micros() - blockStartUs;
        _audioCost.us += blockUs;
        _audioCost.samples += block.sampleCount;
        if (blockUs > _audioCost.blockUsMax) {
            _audioCost.blockUsMax = blockUs;
        }

        processedSamples += static_cast<int>(block.sampleCount);
        if (processedSamples > kMaxSamplesPerLoop) {
            processedSamples = kMaxSamplesPerLoop;
        }
    }

    updateRbBaselineState(now);
    applySilent();  // output.silent from any path (two compares when unchanged)
    _behavior.setOutputsEnabled(rbOutputsEnabled());  // outputs off: update() and shouldStartChirp() do nothing
    applyBandParams();  // PARAM SET detection.band_* takes effect here (two compares when unchanged)

    _behavior.update(now);
    noteEventMoves(now);
    if (_behavior.restsEntered() != _rbLastRestsEntered) {
        // A Behavior reset puts the count back to 0: resync without a line (review 12.0 L7).
        const bool newRest = _behavior.restsEntered() > _rbLastRestsEntered;
        _rbLastRestsEntered = _behavior.restsEntered();
        if (newRest) {
            _events.add(node_events::Kind::Rest, now, 0);
        }
        if (newRest && rbShouldLogDetail()) {
            const BehaviorStatus b = _behavior.status(now);
            serialOut().print("RB rest start reason=");
            serialOut().print(b.lastRestReasonName);
            serialOut().print(" now=");
            serialOut().print(now);
            serialOut().print(" until=");
            serialOut().print(b.restUntilMs);
            serialOut().print(" field_patterns=");
            serialOut().println(_detection.fieldState().recentPatternCount);
        }
    }
    const bool behaviorWouldEmit = _behavior.takeWouldEmit();
    const bool shouldLogWouldEmit = behaviorWouldEmit && rbShouldLogDetail() &&
        (_behavior.lastHeardMs() != _rbLastWouldEmitHeardMs || _behavior.lastDecision() != _rbLastWouldEmitDecision);
    if (shouldLogWouldEmit) {
        const BehaviorStatus b = _behavior.status(now);
        serialOut().print("BEH verdict=");
        serialOut().print(b.lastVerdictTypeName);
        serialOut().print(" heard=");
        serialOut().print(b.lastHeardMs);
        serialOut().print(" now=");
        serialOut().print(now);
        serialOut().print(" decision=");
        serialOut().print(b.lastDecisionName);
        serialOut().print(" block=");
        serialOut().print(b.lastBlockReasonName);
        serialOut().print(" waitMs=");
        serialOut().print(b.waitRemainingMs);
        serialOut().print(" refractoryMs=");
        serialOut().print(b.refractoryRemainingMs);
        serialOut().print(" behaviorSuppressMs=");
        serialOut().print(b.behaviorSuppressRemainingMs);
        serialOut().print(" outputBusy=");
        serialOut().print(b.outputBusy ? 1 : 0);
        serialOut().print(" wouldEmit=");
        serialOut().println(1);
        _rbLastWouldEmitHeardMs = _behavior.lastHeardMs();
        _rbLastWouldEmitDecision = _behavior.lastDecision();
    }

    if (sawI2SSample) {
        const int level = _audioSignal.smoothedSignalMagnitude();
        if (level > _rbLevelMaxSinceStatus) {
            _rbLevelMaxSinceStatus = level;
        }
    }

    if (_behavior.shouldStartChirp()) {
        startEmission(now);
    }
    updateEmissions(now);

    _led.update(now);
    updateLight(now);

    if (_selfTest.active()) {
        updateSelfTest(timebase::nowMs());
    }
}

// The light follows Behavior (decisions/2026-11-13-light-colour-model-and-states.md): the state, the answer's start,
// the idle wait and the bases go to NodeLight, its colour to the driver. 50 updates a second keep the fades smooth;
// a frame equal to the last is not sent, one still going out is skipped (PixelStrip::showHsb).
void Node::updateLight(unsigned long now) {
    static constexpr unsigned long kLightTickMs = 20;
    if (!_light.ready() || _lightManual || now - _lightLastMs < kLightTickMs) {
        return;
    }
    _lightLastMs = now;
    NodeLight::Input in;
    in.nowMs = now;
    switch (_behavior.state()) {
        case ResonantBehavior::State::Idle:
            in.phase = NodeLight::Phase::Idle;
            break;
        case ResonantBehavior::State::HeardPattern:
            in.phase = NodeLight::Phase::Heard;
            break;
        case ResonantBehavior::State::Chirping: {
            // The idle call's announcement and its gap hold the light; the jump comes with the call itself.
            const OutputPhase out = _soundOutput.status().phase;
            in.phase = out == OutputPhase::Announce || out == OutputPhase::AnnounceGap ? NodeLight::Phase::Announce
                                                                                       : NodeLight::Phase::Emitting;
            break;
        }
        case ResonantBehavior::State::Refractory:
            in.phase = NodeLight::Phase::Afterglow;
            break;
    }
    in.answerAtMs = _behavior.waitUntilMs();
    in.idleCallCanCome = _behavior.config().idleEnabled && _behavior.outputsEnabled() && !_behavior.resting(now);
    in.idleFromMs = _behavior.idleScheduledFromMs();
    in.idleAtMs = _behavior.idleNextAtMs();
    in.baseCount = _behavior.baseCount();
    in.ownBase = _behavior.baseBin();
    const NodeLight::Hsb c = _lightFx.update(in);
    _light.showHsb(c.hueDeg, c.sat, c.bright);
}

uint32_t Node::nextFineIndex(bool idleCall) {
    const uint32_t steps = _composer.values().fineSteps;
    if (steps <= 1) {
        _fineIndex = 0;
        return 0;
    }
    if (!_fineSeeded || _fineIndex >= steps) {
        _fineIndex = (steps - 1) / 2;  // start on the middle position, the bin itself for an odd count
        _fineSeeded = true;
    }
    if (idleCall) {
        const bool up = random(2) == 1;
        if (_fineIndex == 0) {
            _fineIndex = 1;
        } else if (_fineIndex == steps - 1) {
            _fineIndex = steps - 2;
        } else {
            _fineIndex = up ? _fineIndex + 1 : _fineIndex - 1;
        }
    }
    return _fineIndex;
}

// A move of the own note goes into the event log with what moved it (Behavior's counters say which); a seed or a
// reseed is 'e'. Only when the note changed, so the status is read rarely.
void Node::noteEventMoves(unsigned long now) {
    const uint32_t hz = _behavior.baseHz();
    if (hz == _eventBaseHz) {
        return;
    }
    const BehaviorStatus b = _behavior.status(now);
    char how = 'e';
    if (b.baseGlides != _eventGlides) {
        how = 'g';
    } else if (b.baseWanders != _eventWanders) {
        how = 'w';
    } else if (b.baseScatters != _eventScatters) {
        how = 's';
    }
    _eventGlides = b.baseGlides;
    _eventWanders = b.baseWanders;
    _eventScatters = b.baseScatters;
    _eventBaseHz = hz;
    _events.add(node_events::Kind::Move, now, hz, 0, how);
}

void Node::applyLightParams() {
    const uint32_t maxMa = _lightFx.values().maxMa;
    _light.setCapMa(static_cast<uint16_t>(maxMa > 0xFFFFU ? 0xFFFFU : maxMa));
}

// Behavior asked for a chirp: start the emission it asked for. A heard pattern is answered with the network
// signal (the hop train); the idle call is an announcement tone, then the call.
void Node::startEmission(unsigned long now) {
    const auto chirpPattern = _behavior.chirpPattern();
    const char* sourceName = _behavior.chirpRequestSourceName();
    if (rbShouldLogDetail()) {
        const BehaviorStatus b = _behavior.status(now);
        serialOut().print("BEH emit start now=");
        serialOut().print(now);
        serialOut().print(" source=");
        serialOut().print(sourceName);
        serialOut().print(" state=");
        serialOut().print(b.stateName);
        serialOut().print(" pattern=");
        serialOut().println(chirpPatternName(chirpPattern));
        serialOut().print("RB emit accepted source=");
        serialOut().print(sourceName);
        serialOut().print(" state=");
        serialOut().print(b.stateName);
        serialOut().print(" pattern=");
        serialOut().println(chirpPatternName(chirpPattern));
    }
    _led.flash(now, 2);
    if (chirpPattern == ChirpPattern::Idle) {
        _events.add(node_events::Kind::Idle, now, _behavior.baseHz());
    } else {
        const bool again = strcmp(sourceName, "again") == 0;  // the own call repeated (BEH-014): it answers no train
        _events.add(node_events::Kind::Answer, now, _behavior.baseHz(), again ? 0 : _eventHeardHz, again ? 'a' : '-');
    }
    // The request from Behavior's ask, the band grid and output.* (NodeSignalComposer): a heard
    // pattern is answered with the hop train, the idle call is announcement, gap, then the call. SoundOutput plays
    // it; own-emit suppression covers its span.
    OutputRequest request = _composer.compose(
        callGrid(), chirpPattern, _behavior.signalShape() == ResonantBehavior::SignalShape::NetworkSignal, 0);
    // The fine pitch (output.fine_*): the base note drifts one fine step up or down at each idle call, turning back
    // at the ends (owner 2026-12-08: "base notes 50 apart, and drift by 50 each"); answers keep it. The bins, the
    // rise and the listening window stay on the 250 Hz grid.
    _composer.applyFineOffset(request, nextFineIndex(chirpPattern == ChirpPattern::Idle));
    bool started = _soundOutput.start(request);
    if (!started && request.kind != OutputRequest::Kind::Pattern) {
        // A train or call that does not start falls back to the pattern.
        serialOut().print("RB emit rejected reason=");
        serialOut().print(outputRejectName(_soundOutput.status().lastReject));
        serialOut().println(" fallback=pattern");
        request.kind = OutputRequest::Kind::Pattern;
        started = _soundOutput.start(request);
    }
    const unsigned long emitSpanMs = started ? _soundOutput.status().spanMs : 0;
    if (started && request.kind == OutputRequest::Kind::HopTrain) {
        printHopShape(request);
    }
    if (started && request.kind == OutputRequest::Kind::IdleCall && rbShouldLogDetail()) {
        serialOut().print("RB emit shape=idle_call announce_hz=");
        serialOut().print(request.announceHz);
        serialOut().print(" announce_ms=");
        serialOut().print(request.announceMs);
        serialOut().print(" gap_ms=");
        serialOut().print(request.announceGapMs);
        serialOut().println(request.hopSteps > 0 ? " then=hop" : " then=chirp");
    }
    if (!started) {
        // Nothing sounds: end the emission at once so Behavior does not wait in Chirping, and book nothing (no own-emit
        // budget, no started count, no self-test window that would never close; review D1.2, 2026-10-26).
        serialOut().print("RB emit rejected reason=");
        serialOut().print(outputRejectName(_soundOutput.status().lastReject));
        serialOut().println(" fallback=none");
        const unsigned long finishedMs = timebase::nowMs();
        _lastOwnChirpEndMs = finishedMs;
        _behavior.notifyChirpFinished(finishedMs);
        return;
    }
    _behavior.notifyChirpStarted(now, emitSpanMs);
    ++_counters.chirpStarted;
    _selfTest.noteChirpStarted(now, sourceName);
}

// The output tick, the idle call's second half (the train after the
// announcement) and the end of an emission.
void Node::updateEmissions(unsigned long now) {
    const uint8_t events = _soundOutput.update();
    if ((events & SoundOutput::kEventCallStarted) != 0 && _soundOutput.callIsHop()) {
        printHopShape(_soundOutput.current());
    }
    if ((events & SoundOutput::kEventFinished) != 0) {
        // Fresh time (SoundOutput stamps it at the actual end): the own-emit
        // tail runs from the toneOff, not from the loop start (issue #31).
        const unsigned long finishedMs = _soundOutput.finishedAtMs();
        _lastOwnChirpEndMs = finishedMs;
        _behavior.notifyChirpFinished(finishedMs);
        _selfTest.noteChirpFinished(finishedMs);  // the actual end, not the loop's now (review 12.0 L9)
    }
}

// --- detection frame -> Behavior -> SoundOutput ---

void Node::processDetectionFrame(const AudioSamplePacket& audioSamplePacket, unsigned long now,
                                 bool selfChirpSuppressed, bool& sawPatternThisLoop) {
    const auto liveFrequencyMeasurementPacket = captureFrequencyMeasurementPacket(audioSamplePacket);
    _detection.observeFrame(audioSamplePacket, liveFrequencyMeasurementPacket, audioSamplePacket.timeMs);
    // A candidate the detector refused never becomes a verdict; with RB log full it gets its own line, so a call
    // that was heard but dismissed shows why (several in one frame: only the last is printed, the count says so).
    const auto reject = _detection.lastDetectorReject();
    if (reject.count != _rbRejectsSeen) {
        if (rbShouldLogDetail()) {
            serialOut().print("RB reject reason=");
            serialOut().print(reject.reason);
            serialOut().print(" duration_ms=");
            serialOut().print(reject.durationMs);
            serialOut().print(" strength=");
            serialOut().print(static_cast<unsigned long>(reject.strength + 0.5f));
            serialOut().print(" matched_mean=");
            serialOut().print(static_cast<unsigned long>(reject.matchedMean + 0.5f));
            serialOut().print(" coverage_ms=");
            serialOut().print(reject.coverageMs);
            serialOut().print(" island_ms=");
            serialOut().print(reject.islandMaxMs);
            serialOut().print(" gap_ms=");
            serialOut().print(reject.gapMaxMs);
            serialOut().print(" new=");
            serialOut().println(reject.count - _rbRejectsSeen);
        }
        _rbRejectsSeen = reject.count;
    }
    // Once a second the loudest detector input against the onset threshold: a call that opened no candidate at all
    // shows whether it arrived too quiet or loud but without an onset.
    if (timing::elapsedSince(now, _rbLevelLastMs, 1000UL)) {
        _rbLevelLastMs = now;
        unsigned long peakHz = 0;
        float held = 0.0f;
        const auto& sc = _detection.scalarTransientConfig();
        const uint32_t heldMs = sc.minCoverageAboveReleaseMs > 0 ? sc.minCoverageAboveReleaseMs : 60;
        const float peak = _detection.takeInputPeak(&peakHz, &held, heldMs);
        if (rbShouldLogDetail()) {
            serialOut().print("RB level peak=");
            serialOut().print(static_cast<unsigned long>(peak + 0.5f));
            serialOut().print(" onset=");
            serialOut().print(static_cast<unsigned long>(sc.onsetDetectionThreshold + 0.5f));
            serialOut().print(" release=");
            serialOut().print(static_cast<unsigned long>(sc.onsetReleaseThreshold + 0.5f));
            // After release so older log parsers still match: the peak's bin and the onset in force there.
            serialOut().print(" hz=");
            serialOut().print(peakHz);
            serialOut().print(" onset_at=");
            serialOut().print(static_cast<unsigned long>(detection::onsetThresholdAt(sc, peakHz) + 0.5f));
            // The level the input held for the detector's coverage time this second (LevelHeld).
            serialOut().print(" held=");
            serialOut().print(static_cast<unsigned long>(held + 0.5f));
            serialOut().print(" held_ms=");
            serialOut().println(heldMs);
        }
    }

    detection::OccurrenceVerdict verdict;
    while (_detection.popOccurrenceVerdict(verdict)) {
        // Outputs off (Settle, ListenForQuiet, silent): Behavior notes the
        // pattern as heard and decides nothing (setOutputsEnabled).
        const bool behaviorSeesVerdict = _behavior.outputsEnabled();
        const auto behaviorDecision = _behavior.handleOccurrenceVerdict(verdict, _detection.fieldState(), now);
        if (behaviorDecision == ResonantBehavior::BehaviorDecision::ConsumedPattern) {
            sawPatternThisLoop = true;
            _eventHeardHz = verdict.primaryLowestBinHz;
        }
        if (verdict.valid) {
            _events.add(node_events::Kind::Heard, now, verdict.primaryLowestBinHz, 0,
                        node_events::decisionLetter(behaviorDecision));
        }

        _counters.noteVerdict(verdict);
        if (verdict.accepted) {
            _led.flash(now, 1);
        }
        if (_selfTest.active()) {
            _selfTest.observeVerdict(verdict, now, _behavior.config().detectionSuppressTailMsOwnEmit);
        }

        if (rbShouldLogDetail()) {
            const BehaviorStatus b = _behavior.status(now);
            serialOut().print("RB verdict=");
            serialOut().print(detection::verdictTypeName(verdict.type));
            serialOut().print(" fieldQuiet=");
            serialOut().print(_detection.fieldState().quiet ? 1 : 0);
            serialOut().print(" fieldActive=");
            serialOut().print(_detection.fieldState().active ? 1 : 0);
            serialOut().print(" fieldDense=");
            serialOut().print(_detection.fieldState().dense ? 1 : 0);
            // Outputs off: Behavior never saw this verdict, so its last
            // decision belongs to an earlier one (issue #31 R2-11).
            serialOut().print(" behaviorEligible=");
            serialOut().print(behaviorSeesVerdict && b.behaviorEligible ? 1 : 0);
            serialOut().print(" decision=");
            serialOut().print(behaviorSeesVerdict ? b.lastDecisionName : "outputs_off");
            serialOut().print(" valid=");
            serialOut().print(verdict.valid ? 1 : 0);
            // Why an invalid one failed: the reject and the first inspection that failed (contrast, amp, shape).
            if (!verdict.valid) {
                serialOut().print(" reject=");
                serialOut().print(detection::verdictRejectReasonName(verdict.rejectReason));
                serialOut().print(" failed=");
                serialOut().print(detection::inspectionTargetName(verdict.firstFailedRequirementTarget));
            }
            // Per-board strength drift, attributed to a sender by nodegroup.py.
            serialOut().print(" strength=");
            serialOut().print(static_cast<unsigned long>(verdict.primaryStrength + 0.5f));
            serialOut().print(" duration_ms=");
            serialOut().print(verdict.primaryDurationMs);
            // The onset crossing and the release in this node's millis: with a trace hold's t= (RB TRACE) they place
            // the heard train against the caller's own call, for the onset lag of the firefly-sync bench check.
            serialOut().print(" start_ms=");
            serialOut().print(verdict.primaryStartMs);
            serialOut().print(" heard_ms=");
            serialOut().print(verdict.primaryHeardAtMs);
            if (b.config.firefly) {
                // BEH-013: the clock after this train (decision= says what the train did to it).
                serialOut().print(" clock=");
                serialOut().print(b.fireflyMode);
                serialOut().print(" phase=");
                serialOut().print(b.fireflyPhasePermille);
            }
            serialOut().print(" profile=");
            serialOut().println(profileName());
            printInspectionFacts(verdict.occurrenceId);
        }
    }
}

// RB inspect: each check of the verdict's inspection, observed class / required class and the value behind it
// (InspectionFacts.h). The facts are the latest inspection's; a second one in the same frame would replace them, so
// a mismatched id prints stale=1 instead of another occurrence's values.
void Node::printInspectionFacts(unsigned long occurrenceId) const {
    const detection::InspectionFacts& f = _detection.lastInspectionFacts();
    serialOut().print("RB inspect id=");
    serialOut().print(occurrenceId);
    if (!f.present || f.occurrenceId != occurrenceId) {
        serialOut().println(" stale=1");
        return;
    }
    for (uint8_t i = 0; i < f.count; ++i) {
        const auto& m = f.modules[i];
        serialOut().print(' ');
        serialOut().print(detection::inspectionTargetName(m.target));
        serialOut().print('=');
        if (m.skipped) {
            serialOut().print("skipped");
            continue;
        }
        serialOut().print(detection::strengthClassName(m.observed));
        serialOut().print('/');
        serialOut().print(detection::strengthClassName(m.required));
        serialOut().print(':');
        serialOut().print(m.value, m.value < 100.0f ? 2 : 0);
    }
    serialOut().print(" rising=");
    serialOut().print(f.shapeRisingSteps);
    serialOut().print(" bins_hz=");
    serialOut().print(f.shapeLowestBinHz);
    serialOut().print('-');
    serialOut().println(f.shapeHighestBinHz);
}

// --- logging / summaries ---

bool Node::rbShouldLogDetail() const {
    return _rbLogMode == RbLogMode::Full;
}

detection::FrequencyBandMeasurementPacket Node::captureFrequencyMeasurementPacket(
    const AudioSamplePacket& audioSamplePacket) const {
    return detection::buildFrequencyMeasurementPacket(_freqBandStream, audioSamplePacket);
}
