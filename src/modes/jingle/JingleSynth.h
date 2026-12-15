#pragma once

#include <stdint.h>

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "../../hal/AudioSourceI2S.h"
#include "Instruments.h"

/*
JingleSynth (jingle mode): the sound of one node, an instrument's note plus drum hits, written to the amp.

The jingle mode's own writer, beside the Node's I2sToneOutput rather than inside it, so the Node's sound path stays
as it is (docs/decisions/2026-12-15-jingle-instruments-and-drums.md). Same pattern: a task on core 0 renders one DMA
block at a time and blocks in AudioSourceI2S::writeTx, so I2S paces it; noteOn / noteOff / drum only hand a request
over and return at once, and a change lands on the next block (8 ms at 16 kHz).

A note is the instrument's overtones (Instruments.h) from a sine table, under its envelope (computed per block,
interpolated across it) and a short release; a drum hit is a clip computed at begin(), mixed over the note.

Owns: the writer task, the waveform and envelope, the drum clips' memory.
Does not: know the score or the clock (JingleApp and Player do), install the port (JingleApp does).
*/
class JingleSynth {
public:
    explicit JingleSynth(AudioSourceI2S& port);

    // Builds the sine table and the drum clips (once), then starts the task. Call after the port is installed, so
    // the clips use its sample rate. False when the drum clips did not fit in RAM (notes still play).
    bool begin();

    // A new note (also a repeat of the same pitch: its envelope starts over) on `instrument`.
    void noteOn(uint32_t hz, uint8_t instrument);
    // The note ends through the release.
    void noteOff();
    // A drum hit, over whatever note plays.
    void drum(uint8_t code);
    // Silence now: the note and any hit (a short release, no click).
    void stopAll();

    // The output level, 0..100 % of the build's tone amplitude; takes effect from the next block.
    void setVolume(uint8_t pct) { _volume = static_cast<float>(pct > 100 ? 100 : pct) / 100.0f; }

    bool drumsReady() const { return _drumsReady; }

private:
    static void taskEntry(void* self);
    void run();
    void renderBlock(int32_t* frames, size_t frameCount);

    AudioSourceI2S& _port;
    TaskHandle_t _task = nullptr;
    uint32_t _sampleRateHz = 16000;
    bool _drumsReady = false;
    volatile float _volume = 1.0f;  // written by the app's loop, read by the task once per block

    // Handoff, caller -> task, under _mux. Each request carries a serial so the task sees a repeat as new.
    portMUX_TYPE _mux = portMUX_INITIALIZER_UNLOCKED;
    uint32_t _reqNoteSerial = 0;
    uint32_t _reqHz = 0;
    uint8_t _reqInstrument = 0;
    bool _reqOn = false;
    uint32_t _reqDrumSerial = 0;
    uint8_t _reqDrum = 0;
    bool _reqStopDrum = false;

    // Task-only state.
    uint32_t _noteSerial = 0;
    uint32_t _drumSerial = 0;
    uint32_t _phase = 0;
    uint32_t _step = 0;
    const jingle::InstrumentShape* _shape = nullptr;
    size_t _harmonics = 1;
    float _norm = 1.0f;
    bool _on = false;
    uint32_t _onSamples = 0;     // samples since the note began
    float _level = 0.0f;         // the envelope at the end of the last block
    float _releaseFrom = 0.0f;   // the level when the note was released
    uint32_t _releaseLeft = 0;   // samples left in the release
    const int16_t* _clip = nullptr;
    size_t _clipCount = 0;
    size_t _clipPos = 0;

    int16_t* _drumClip[jingle::kDrumCount] = {};
    size_t _drumCount[jingle::kDrumCount] = {};
};
