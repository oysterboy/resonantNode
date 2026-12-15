#pragma once

#include <stdint.h>

#include "../../app/SerialLine.h"
#include "../../hal/AudioSourceI2S.h"
#include "../../hal/PixelStrip.h"
#include "../../net/NetGateway.h"
#include "../../net/NodeNet.h"
#include "JingleLight.h"
#include "JingleSynth.h"
#include "Score.h"

/*
JingleApp (jingle mode, esp32dev-jingle; README.md in this folder)

A node that plays one voice of a piece of music. The voice arrives as text over the radio (JINGLE LOAD, a few
frames), and one broadcast JINGLE GO starts every node on the same beat: each takes the first copy it receives and
begins `in` ms later, so the nodes differ only by the radio's delivery jitter (a few ms), not by any shared clock.
The nodes of the room each play a voice; together they are the polyphony (a node renders one tone at a time).

Commands, by USB or by radio (net/RemoteCommandPolicy.h allows JINGLE):
  JINGLE LOAD <part> <notes>   part 0 starts a new voice, parts 1, 2, ... append in order (Score.h for the text)
  JINGLE GO [in=<ms>] [bpm=<n>]  start after `in` ms (default 1500) at `bpm` quarter notes per minute (default 120)
  JINGLE SAVE                  keep this voice over a reboot (NVS namespace "jingle"; JINGLE FORGET erases it)
  JINGLE STOP                  silence at once
  JINGLE STATUS                state, notes, ticks, crc (the sender checks that every part arrived)
  JINGLE TONE <hz> [ms]        one test tone (30-7900 Hz, default 500 ms)
  JINGLE LIGHT [hold= decay= rest= idle=] [save]   the light's levels (JingleLight.h); no arguments: show them
  JINGLE VOL [0..100] [save]   the output level in % of the build's amplitude; no arguments: show it
  NET PING, OTA                as on the other modes

A voice has an instrument (`@name` in its text, Instruments.h) and may hold drum hits; JingleSynth renders both.
The light (the strip on LIGHT_PIN, when the build has one) pulses in the colour of each note's register
(JingleLight.h).

Owns: the I2S port and the synth, the voice and its stored copy, its clock, the light, the radio's receive side.
Does not: listen (no detection, no mic reads), decide who plays which voice (tools/jingle/jingle.py), keep params
(the Node's NVS store "params" stays untouched, as in the echo modes: the voice has its own namespace).
*/
class JingleApp {
public:
    JingleApp();

    void begin();
    void update();

private:
    enum class State : uint8_t {
        Empty,
        Loaded,
        Waiting,
        Playing
    };

    void pollUsb();
    void pollNet();
    void handleLine(const char* line);
    void handleJingle(const char* line);
    void handleLoad(const char* args);
    void handleGo(const char* args);
    void handleTone(const char* args);
    void handleLight(const char* args);
    void loadStoredLight();
    void handleVolume(const char* args);
    void saveVoice();
    void forgetVoice();
    void loadStoredVoice();
    void updateLight(uint32_t now);
    void handleOtaCommand(const char* line);
    void stopPlaying(const char* why);
    void applyOutput(uint32_t now);
    State state(uint32_t now) const;
    void printStatus();
    void printNetStatus();
    static const char* stateName(State s);

    AudioSourceI2S _i2sPort;
    JingleSynth _synth;
    NodeNet _net;
    NetGateway _netGateway{_net};
    serial_line::LineReader<serial_line::kCommandLineMax> _usbLine;
    const char* _nodeName = "unknown";

    jingle::Score _score;
    jingle::Player _player;
    int _nextPart = 0;       // the part JINGLE LOAD takes next; 0 = a new voice
    uint32_t _bpm = 0;       // of the last GO
    uint32_t _startMs = 0;   // when the last GO's first beat falls
    uint32_t _noteCount = 0;  // notes played since the GO
    bool _toneOn = false;      // a note or a hit is sounding (what the light shows)
    uint8_t _toneMidi = 0;     // its pitch or DrumCode
    uint32_t _noteSerial = 0;  // the Player's note counter when the sounding note began
    bool _testTone = false;
    // The voice kept in NVS: its checksum, valid once a save or a boot load has read it.
    bool _savedValid = false;
    uint16_t _savedCrc = 0;
    PixelStrip _light;
    uint32_t _lightLastMs = 0;
    uint32_t _noteOnMs = 0;  // when the sounding note began, for the light
    uint32_t _testToneOffMs = 0;
    jingle::LightSettings _lightSettings;
    bool _lightSaved = false;
    uint8_t _volumePct = 100;
    bool _volumeSaved = false;
};
