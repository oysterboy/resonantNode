#include "JingleApp.h"

#include <Arduino.h>
#include <Preferences.h>
#include <string.h>

#include "../../app/BoardConfig.h"
#include "../../app/BuildInfo.h"
#include "../../app/FirmwareOta.h"
#include "../../app/NodeRoster.h"
#include "../../app/SerialOut.h"
#include "../../app/TextParse.h"
#include "../../app/TimeBase.h"
#include "../../net/RemoteCommandPolicy.h"

using text_parse::equalsIgnoreCase;
using text_parse::startsWithWordIgnoreCase;

namespace {

constexpr uint32_t kDefaultGoDelayMs = 1500;
constexpr uint32_t kMaxGoDelayMs = 60000;
constexpr uint32_t kDefaultBpm = 120;
constexpr uint32_t kMinBpm = 30;
constexpr uint32_t kMaxBpm = 300;
constexpr uint32_t kMaxTestToneMs = 5000;
// Below the score's floor (kMinMidi, about 104 Hz), so a listening test can find where the speaker stops carrying.
constexpr uint32_t kMinTestToneHz = 30;
constexpr const char* kNvsNamespace = "jingle";  // not the Node's "params": a board keeps its Node saves
constexpr const char* kNvsKey = "voice";
constexpr const char* kNvsInstrumentKey = "inst";  // apart from the notes: a voice saved before instruments loads
constexpr const char* kNvsLightKey = "light";
constexpr const char* kNvsVolumeKey = "vol";

// The value of `key` as a whole number among the tokens of `args`; false when the key is absent or not a number.
bool numberArg(const char* args, const char* key, uint32_t& out) {
    char value[12];
    return text_parse::keyValue(args, key, value, sizeof(value)) && text_parse::parseUnsigned(value, out);
}

}  // namespace

JingleApp::JingleApp()
    : _i2sPort(runtime::kDefaultAudioI2SSckPin, runtime::kDefaultAudioI2SWsPin, runtime::kDefaultAudioI2SDataPin,
               static_cast<int>(runtime::kDefaultAudioI2SSampleRateHz),
               static_cast<int>(runtime::kDefaultAudioI2SBitsPerSample), runtime::kDefaultAudioI2SDataOutPin),
      _synth(_i2sPort) {}

void JingleApp::begin() {
    printBuildIdentity(serialOut(), "jingle");
    const roster::Entry* me = roster::find(ESP.getEfuseMac());
    _nodeName = me != nullptr ? me->name : "unknown";
    // The port is installed only so the amp's clocks run; the mic is never read, so the RX queue overflows harmlessly.
    _i2sPort.begin();
    const bool drums = _synth.begin();
    const bool netUp = _net.begin();
    _netGateway.begin();
    const bool lightUp = LIGHT_PIN >= 0 && _light.begin(LIGHT_PIN, LIGHT_PIXELS, LIGHT_MAX_MA);
    loadStoredVoice();
    loadStoredLight();
    serialOut().print("JINGLE boot node=");
    serialOut().print(_nodeName);
    serialOut().print(" stored_notes=");
    serialOut().print(static_cast<unsigned long>(_savedValid ? _score.size() : 0));
    serialOut().print(" inst=");
    serialOut().print(jingle::instrumentName(_score.instrument()));
    serialOut().print(" drums=");
    serialOut().print(drums ? 1 : 0);
    serialOut().print(" light=");
    serialOut().print(lightUp ? 1 : 0);
    serialOut().print(" net_started=");
    serialOut().print(netUp ? 1 : 0);
    serialOut().print(" channel=");
    serialOut().println(NET_CHANNEL);
    serialOut().println("JINGLE CMD: LOAD <part> <notes> / SAVE / FORGET / GO [in=ms] [bpm=n] / STOP / STATUS / TONE "
                        "<hz> [ms] / LIGHT [hold= decay= rest= idle=] [save] / VOL [0..100] [save]");
}

void JingleApp::update() {
    pollUsb();
    pollNet();
    const uint32_t now = timebase::nowMs();
    applyOutput(now);
    updateLight(now);
    ota::confirmRunningImage(serialOut(), _net.started());
}

void JingleApp::pollUsb() {
    serial_line::pollLines(Serial, _usbLine, serialOut(),
                           "ERR line_too_long max=", [this](const char* line) { handleLine(line); });
}

// The receive side of the radio, as in the echo modes: a command for this node (or "*") runs as if typed, and what it
// prints goes back as the reply. One frame per pass, and only with room in the UART ring.
void JingleApp::pollNet() {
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
        _netGateway.handleLogFrame(f);
        return;
    }
    if (f.type == net::FrameType::Reply || !net::targetMatches(f.target, _nodeName)) {
        return;
    }
    // GO's start time is taken here, from the moment the first copy of the broadcast is handled.
    NetGateway::ReplyScope reply(_netGateway, received.mac, f.seq, _nodeName);
    if (equalsIgnoreCase(f.text, "NET PING")) {
        printNetStatus();
    } else if (startsWithWordIgnoreCase(f.text, "OTA") || startsWithWordIgnoreCase(f.text, "JINGLE")) {
        handleLine(f.text);
    } else {
        serialOut().println("NET ERR not_in_jingle (JINGLE, OTA, NET PING)");
    }
    ++_net.stats().commandsRun;
}

void JingleApp::handleLine(const char* line) {
    if (startsWithWordIgnoreCase(line, "JINGLE")) {
        handleJingle(line);
    } else if (startsWithWordIgnoreCase(line, "OTA")) {
        handleOtaCommand(line);
    } else if (equalsIgnoreCase(line, "STATUS")) {
        printStatus();
    } else {
        serialOut().println("JINGLE ERR unknown_command (JINGLE LOAD / GO / STOP / STATUS / TONE / LIGHT, OTA)");
    }
}

void JingleApp::handleJingle(const char* line) {
    const char* args = text_parse::rest(line, "JINGLE");
    if (startsWithWordIgnoreCase(args, "LOAD")) {
        handleLoad(text_parse::rest(args, "LOAD"));
    } else if (startsWithWordIgnoreCase(args, "GO")) {
        handleGo(text_parse::rest(args, "GO"));
    } else if (equalsIgnoreCase(args, "SAVE")) {
        saveVoice();
    } else if (equalsIgnoreCase(args, "FORGET")) {
        forgetVoice();
    } else if (equalsIgnoreCase(args, "STOP")) {
        stopPlaying("stop");
    } else if (equalsIgnoreCase(args, "STATUS") || *args == '\0') {
        printStatus();
    } else if (startsWithWordIgnoreCase(args, "TONE")) {
        handleTone(text_parse::rest(args, "TONE"));
    } else if (startsWithWordIgnoreCase(args, "LIGHT")) {
        handleLight(text_parse::rest(args, "LIGHT"));
    } else if (startsWithWordIgnoreCase(args, "VOL")) {
        handleVolume(text_parse::rest(args, "VOL"));
    } else {
        serialOut().println(
            "JINGLE ERR unknown_command (LOAD / SAVE / FORGET / GO / STOP / STATUS / TONE / LIGHT / VOL)");
    }
}

// JINGLE LOAD <part> <notes>: part 0 starts a new voice, every later part must be the next one. A part that is not
// the next (one was lost) refuses the rest; the sender sees it in STATUS and sends the voice again.
void JingleApp::handleLoad(const char* args) {
    uint32_t part = 0;
    char partText[8];
    size_t n = 0;
    while (args[n] != '\0' && args[n] != ' ' && n + 1 < sizeof(partText)) {
        partText[n] = args[n];
        ++n;
    }
    partText[n] = '\0';
    if (n == 0 || (args[n] != ' ' && args[n] != '\0') || !text_parse::parseUnsigned(partText, part)) {
        serialOut().println("JINGLE ERR load_part (JINGLE LOAD <part> <notes>)");
        return;
    }
    if (part == 0) {
        stopPlaying(nullptr);  // a new voice replaces what plays
        _score.clear();
        _nextPart = 0;
    } else if (static_cast<int>(part) != _nextPart) {
        serialOut().print("JINGLE ERR load_gap expected=");
        serialOut().print(_nextPart);
        serialOut().print(" got=");
        serialOut().println(part);
        _nextPart = -1;  // nothing more is taken until part 0 comes again
        return;
    }
    if (_nextPart < 0) {
        serialOut().println("JINGLE ERR load_gap (send part 0 again)");
        return;
    }
    if (!_score.append(args + n)) {
        serialOut().print("JINGLE ERR load_notes part=");
        serialOut().println(part);
        _nextPart = -1;
        return;
    }
    _nextPart = static_cast<int>(part) + 1;
    serialOut().print("JINGLE load part=");
    serialOut().print(part);
    serialOut().print(" notes=");
    serialOut().print(static_cast<unsigned long>(_score.size()));
    serialOut().print(" ticks=");
    serialOut().print(_score.totalTicks());
    serialOut().print(" inst=");
    serialOut().print(jingle::instrumentName(_score.instrument()));
    serialOut().print(" crc=");
    serialOut().println(_score.checksum(), HEX);
}

// JINGLE GO [in=<ms>] [bpm=<n>]. A tick is a sixteenth: 15,000,000 / bpm microseconds.
void JingleApp::handleGo(const char* args) {
    if (_score.size() == 0 || _nextPart < 0) {
        serialOut().println("JINGLE ERR go_no_voice (JINGLE LOAD first)");
        return;
    }
    uint32_t inMs = kDefaultGoDelayMs;
    uint32_t bpm = kDefaultBpm;
    if ((strstr(args, "in=") != nullptr && !numberArg(args, "in=", inMs)) ||
        (strstr(args, "bpm=") != nullptr && !numberArg(args, "bpm=", bpm)) || inMs > kMaxGoDelayMs || bpm < kMinBpm ||
        bpm > kMaxBpm) {
        serialOut().println("JINGLE ERR go_args (in=0..60000 bpm=30..300)");
        return;
    }
    stopPlaying(nullptr);
    const uint32_t now = timebase::nowMs();
    _startMs = now + inMs;
    _bpm = bpm;
    _noteCount = 0;
    _player.start(_score, _startMs, 15000000UL / bpm);
    serialOut().print("JINGLE go in_ms=");
    serialOut().print(inMs);
    serialOut().print(" bpm=");
    serialOut().print(bpm);
    serialOut().print(" length_ms=");
    serialOut().println(_player.lengthMs(_score));
}

void JingleApp::handleTone(const char* args) {
    uint32_t hz = 0;
    uint32_t ms = 500;
    char first[8];
    size_t n = 0;
    while (args[n] != '\0' && args[n] != ' ' && n + 1 < sizeof(first)) {
        first[n] = args[n];
        ++n;
    }
    first[n] = '\0';
    const char* second = args + n;
    while (*second == ' ') {
        ++second;
    }
    if (!text_parse::parseUnsigned(first, hz) || hz < kMinTestToneHz || hz > runtime::kMaxToneHz ||
        (*second != '\0' && !text_parse::parseUnsigned(second, ms)) || ms == 0 || ms > kMaxTestToneMs) {
        serialOut().println("JINGLE ERR tone_args (JINGLE TONE <30..7900 Hz> [1..5000 ms])");
        return;
    }
    stopPlaying(nullptr);
    _synth.noteOn(hz, 0);  // the plain sine: the test measures the speaker, not an instrument
    _toneOn = true;
    _testTone = true;
    _testToneOffMs = timebase::nowMs() + ms;
    serialOut().print("JINGLE tone hz=");
    serialOut().print(hz);
    serialOut().print(" ms=");
    serialOut().println(ms);
}

// Ends what plays; `why` null = silently (a new load or GO replaces it).
void JingleApp::stopPlaying(const char* why) {
    const bool was = _player.running() || _testTone;
    _player.stop();
    _testTone = false;
    _synth.stopAll();
    _toneOn = false;
    _toneMidi = 0;
    if (why != nullptr) {
        serialOut().print("JINGLE ");
        serialOut().print(why);
        serialOut().println(was ? " playing=0" : " (idle)");
    }
}

// Once per pass: bring the sound to what the voice's clock says. Each note the Player begins starts once (its own
// envelope, or its drum clip); a change lands on the synth's next 8 ms block, far below a note's length.
void JingleApp::applyOutput(uint32_t now) {
    if (_testTone) {
        if (static_cast<int32_t>(now - _testToneOffMs) >= 0) {
            _synth.noteOff();
            _toneOn = false;
            _testTone = false;
        }
        return;
    }
    if (!_player.running()) {
        return;
    }
    const bool running = _player.update(now);
    const bool sounding = running && _player.sounding();
    if (sounding) {
        if (!_toneOn || _player.noteSerial() != _noteSerial) {
            _noteSerial = _player.noteSerial();
            _noteOnMs = now;
            ++_noteCount;
            _toneMidi = _player.midi();
            if (jingle::isDrum(_toneMidi)) {
                _synth.drum(_toneMidi);
            } else {
                _synth.noteOn(jingle::midiToHz(_toneMidi), _score.instrument());
            }
            _toneOn = true;
        }
    } else if (_toneOn) {
        if (!jingle::isDrum(_toneMidi)) {
            _synth.noteOff();
        }
        _toneOn = false;
        _toneMidi = 0;
    }
    if (!running) {
        serialOut().print("JINGLE done notes_played=");
        serialOut().println(_noteCount);
    }
}

JingleApp::State JingleApp::state(uint32_t now) const {
    if (_player.running()) {
        return _player.waiting(now) ? State::Waiting : State::Playing;
    }
    return _score.size() > 0 && _nextPart >= 0 ? State::Loaded : State::Empty;
}

const char* JingleApp::stateName(State s) {
    switch (s) {
        case State::Empty:
            return "empty";
        case State::Loaded:
            return "loaded";
        case State::Waiting:
            return "waiting";
        case State::Playing:
            return "playing";
    }
    return "unknown";
}

void JingleApp::printStatus() {
    serialOut().print("JINGLE node=");
    serialOut().print(_nodeName);
    serialOut().print(" state=");
    serialOut().print(stateName(state(timebase::nowMs())));
    serialOut().print(" notes=");
    serialOut().print(static_cast<unsigned long>(_score.size()));
    serialOut().print(" ticks=");
    serialOut().print(_score.totalTicks());
    serialOut().print(" inst=");
    serialOut().print(jingle::instrumentName(_score.instrument()));
    serialOut().print(" crc=");
    serialOut().print(_score.checksum(), HEX);
    serialOut().print(" saved=");
    serialOut().print(_savedValid && _score.size() > 0 && _savedCrc == _score.checksum() ? 1 : 0);
    serialOut().print(" next_part=");
    serialOut().print(_nextPart);
    serialOut().print(" bpm=");
    serialOut().print(_bpm);
    serialOut().print(" build=");
    serialOut().println(BUILD_GIT_SHA);
}

void JingleApp::printNetStatus() {
    const NodeNet::Stats& st = _net.stats();
    serialOut().print("NET node=");
    serialOut().print(_nodeName);
    serialOut().print(" role=jingle started=");
    serialOut().print(_net.started() ? 1 : 0);
    serialOut().print(" build=");
    serialOut().print(BUILD_GIT_SHA);
    serialOut().print(" uptime_s=");
    serialOut().print(timebase::nowMs() / 1000UL);
    serialOut().print(" rx=");
    serialOut().print(st.rxFrames);
    serialOut().print(" rejected=");
    serialOut().print(st.rxRejected);
    serialOut().print(" queue_full=");
    serialOut().print(st.rxQueueFull);
    serialOut().print(" tx=");
    serialOut().print(st.txFrames);
    serialOut().print(" tx_failed=");
    serialOut().print(st.txFailed);
    serialOut().print(" outbox_full=");
    serialOut().println(st.txOutboxFull);
}

// Firmware over WiFi, as on the other modes: send what the outbox holds before WiFi takes the radio off its channel.
void JingleApp::handleOtaCommand(const char* line) {
    stopPlaying(nullptr);
    if (_net.started()) {
        _net.flush(1500);
    }
    ota::runCommand(line, serialOut());
    if (_net.started()) {
        _net.restoreChannel();
    }
}

// JINGLE SAVE: the voice in NVS, so it survives a reboot or a power cycle. Not while it plays: a flash write can stall
// the loop for a few ms, and the writer task must not hear it.
void JingleApp::saveVoice() {
    if (_score.size() == 0 || _nextPart < 0) {
        serialOut().println("JINGLE ERR save_no_voice (JINGLE LOAD first)");
        return;
    }
    if (_player.running() || _testTone) {
        serialOut().println("JINGLE ERR save_busy (JINGLE STOP first)");
        return;
    }
    uint8_t bytes[jingle::kMaxNotes * jingle::Score::kBytesPerNote];
    const size_t n = _score.toBytes(bytes, sizeof(bytes));
    Preferences prefs;
    const bool ok = n > 0 && prefs.begin(kNvsNamespace, false) && prefs.putBytes(kNvsKey, bytes, n) == n &&
        prefs.putUChar(kNvsInstrumentKey, _score.instrument()) == 1;
    prefs.end();
    if (!ok) {
        serialOut().println("JINGLE ERR save_failed (NVS)");
        return;
    }
    _savedValid = true;
    _savedCrc = _score.checksum();
    serialOut().print("JINGLE saved notes=");
    serialOut().print(static_cast<unsigned long>(_score.size()));
    serialOut().print(" crc=");
    serialOut().println(_savedCrc, HEX);
}

void JingleApp::forgetVoice() {
    Preferences prefs;
    if (prefs.begin(kNvsNamespace, false)) {
        prefs.remove(kNvsKey);
        prefs.remove(kNvsInstrumentKey);
    }
    prefs.end();
    _savedValid = false;
    serialOut().println("JINGLE forgot the stored voice (the one in memory stays until reboot)");
}

// At boot: the stored voice, if any, is the loaded one. A new JINGLE LOAD part 0 replaces it.
void JingleApp::loadStoredVoice() {
    Preferences prefs;
    if (!prefs.begin(kNvsNamespace, false)) {
        return;
    }
    uint8_t bytes[jingle::kMaxNotes * jingle::Score::kBytesPerNote];
    const size_t len = prefs.isKey(kNvsKey) ? prefs.getBytes(kNvsKey, bytes, sizeof(bytes)) : 0;
    const uint8_t instrument = prefs.isKey(kNvsInstrumentKey) ? prefs.getUChar(kNvsInstrumentKey, 0) : 0;
    prefs.end();
    if (len > 0 && _score.fromBytes(bytes, len) && _score.setInstrument(instrument)) {
        _nextPart = 0;
        _savedValid = true;
        _savedCrc = _score.checksum();
    } else {
        _score.clear();
    }
}

// The light, 50 frames a second (the driver sends nothing when a frame equals the last).
void JingleApp::updateLight(uint32_t now) {
    if (!_light.ready() || now - _lightLastMs < 20UL) {
        return;
    }
    _lightLastMs = now;
    const bool playing = _player.running() && !_player.waiting(now);
    const jingle::LightHsb c =
        jingle::lightFrame(playing, _toneOn && !_testTone, _toneMidi, now - _noteOnMs, _lightSettings);
    _light.showHsb(c.hueDeg, c.sat, c.bright);
}

// JINGLE LIGHT [hold=0..100] [decay=20..5000] [rest=0..100] [idle=0..100] [save]: the light's levels, kept in the
// "jingle" namespace with the voice (not the Node's params, which PARAM RESET in any mode would clear).
void JingleApp::handleLight(const char* args) {
    jingle::LightSettings next = _lightSettings;
    uint32_t v = 0;
    bool ok = true;
    if (strstr(args, "hold=") != nullptr) {
        ok = ok && numberArg(args, "hold=", v) && v <= 100;
        next.holdPct = static_cast<uint8_t>(v);
    }
    if (strstr(args, "decay=") != nullptr) {
        ok = ok && numberArg(args, "decay=", v) && v >= 20 && v <= 5000;
        next.decayMs = static_cast<uint16_t>(v);
    }
    if (strstr(args, "rest=") != nullptr) {
        ok = ok && numberArg(args, "rest=", v) && v <= 100;
        next.restPct = static_cast<uint8_t>(v);
    }
    if (strstr(args, "idle=") != nullptr) {
        ok = ok && numberArg(args, "idle=", v) && v <= 100;
        next.idlePct = static_cast<uint8_t>(v);
    }
    if (!ok) {
        serialOut().println("JINGLE ERR light_args (hold=0..100 decay=20..5000 rest=0..100 idle=0..100 [save])");
        return;
    }
    _lightSettings = next;
    if (strstr(args, "save") != nullptr) {
        if (_player.running() || _testTone) {
            serialOut().println("JINGLE ERR save_busy (JINGLE STOP first)");
            return;
        }
        const uint8_t bytes[5] = {_lightSettings.holdPct, static_cast<uint8_t>(_lightSettings.decayMs & 0xFF),
                                  static_cast<uint8_t>(_lightSettings.decayMs >> 8), _lightSettings.restPct,
                                  _lightSettings.idlePct};
        Preferences prefs;
        _lightSaved = prefs.begin(kNvsNamespace, false) && prefs.putBytes(kNvsLightKey, bytes, sizeof(bytes)) == 5;
        prefs.end();
    }
    serialOut().print("JINGLE light hold=");
    serialOut().print(_lightSettings.holdPct);
    serialOut().print(" decay=");
    serialOut().print(_lightSettings.decayMs);
    serialOut().print(" rest=");
    serialOut().print(_lightSettings.restPct);
    serialOut().print(" idle=");
    serialOut().print(_lightSettings.idlePct);
    serialOut().print(" saved=");
    serialOut().println(_lightSaved ? 1 : 0);
}

// At boot: stored light levels, if any and in range; otherwise the build's defaults.
void JingleApp::loadStoredLight() {
    Preferences prefs;
    if (!prefs.begin(kNvsNamespace, false)) {
        return;
    }
    uint8_t bytes[5] = {};
    const size_t len = prefs.isKey(kNvsLightKey) ? prefs.getBytes(kNvsLightKey, bytes, sizeof(bytes)) : 0;
    prefs.end();
    const uint16_t decay = static_cast<uint16_t>(bytes[1] | (bytes[2] << 8));
    if (len == 5 && bytes[0] <= 100 && decay >= 20 && decay <= 5000 && bytes[3] <= 100 && bytes[4] <= 100) {
        _lightSettings.holdPct = bytes[0];
        _lightSettings.decayMs = decay;
        _lightSettings.restPct = bytes[3];
        _lightSettings.idlePct = bytes[4];
        _lightSaved = true;
    }
    if (prefs.begin(kNvsNamespace, true)) {
        const bool stored = prefs.isKey(kNvsVolumeKey);
        const uint8_t vol = stored ? prefs.getUChar(kNvsVolumeKey, 100) : 100;
        prefs.end();
        if (stored && vol <= 100) {
            _volumePct = vol;
            _volumeSaved = true;
        }
    }
    _synth.setVolume(_volumePct);
}

// JINGLE VOL [0..100] [save]: the output level, kept in the "jingle" namespace like the light's levels. Changing it
// while playing is fine (the synth reads it once per block); saving waits for STOP like the other saves.
void JingleApp::handleVolume(const char* args) {
    while (*args == ' ') {
        ++args;
    }
    if (*args >= '0' && *args <= '9') {
        const unsigned long v = strtoul(args, nullptr, 10);
        if (v > 100) {
            serialOut().println("JINGLE ERR vol_range (0..100 [save])");
            return;
        }
        _volumePct = static_cast<uint8_t>(v);
        _synth.setVolume(_volumePct);
    }
    if (strstr(args, "save") != nullptr) {
        if (_player.running() || _testTone) {
            serialOut().println("JINGLE ERR save_busy (JINGLE STOP first)");
            return;
        }
        Preferences prefs;
        _volumeSaved = prefs.begin(kNvsNamespace, false) && prefs.putUChar(kNvsVolumeKey, _volumePct) == 1;
        prefs.end();
    }
    serialOut().print("JINGLE vol=");
    serialOut().print(_volumePct);
    serialOut().print(" saved=");
    serialOut().println(_volumeSaved ? 1 : 0);
}
