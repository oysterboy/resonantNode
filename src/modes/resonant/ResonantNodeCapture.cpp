// Room capture by radio (owner 2026-12-17: a map of the room's echo, the own call and the neighbours' calls, read
// with nobody at the boards): RB TRACE and RB CLIP over audio/RoomCapture.h. Both tap the raw mic before detection,
// so the Node's own call is in them too. Their memory is on the heap only while they are on: static RAM is full and
// the heap had ~75 KB free on 2026-12-17 (RB STATUS heap.free).
#include "ResonantNodeApp.h"
#include <Arduino.h>
#include <stdlib.h>
#include "../../app/SerialOut.h"
#include "../../app/TextParse.h"

namespace {
constexpr uint32_t kTraceWindowMs = 8;      // 128 samples at 16 kHz: a Goertzel ~125 Hz wide
constexpr size_t kTraceWindowsMax = 375;    // 3 s
constexpr size_t kTraceWindowsDefault = 250;
constexpr uint32_t kClipMsMax = 2000;       // 32 KB at 16 kHz, of the ~75 KB free
constexpr size_t kClipGetMax = 1440;        // bytes per RB CLIP get: ~2 KB of text, about 9 reply frames
constexpr size_t kClipLineBytes = 144;      // 192 base64 chars per line
constexpr size_t kTraceLineValues = 96;     // 192 hex chars per line

uint32_t uintKey(const char* text, const char* key, uint32_t fallback) {
    char value[16];
    uint32_t out = fallback;
    if (text_parse::keyValue(text, key, value, sizeof(value))) {
        text_parse::parseUnsigned(value, out);
    }
    return out;
}

void printHex(uint8_t v) {
    static const char kHex[] = "0123456789abcdef";
    serialOut().print(kHex[v >> 4]);
    serialOut().print(kHex[v & 15]);
}
}  // namespace

void Node::captureBlock(const int32_t* samples, uint16_t count) {
    if (!_trace.running() && !_clip.recording()) {
        return;
    }
    for (uint16_t i = 0; i < count; ++i) {
        _trace.push(samples[i]);
        _clip.push(samples[i]);
    }
}

void Node::handleTraceCommand(const char* line) {
    const char* args = text_parse::rest(line, "RB TRACE");
    const uint32_t rate = _audioSource.sampleRateHz() > 0 ? _audioSource.sampleRateHz() : 16000U;
    if (text_parse::startsWithWordIgnoreCase(args, "on")) {
        const uint32_t hz = uintKey(args, "hz=", 3000);
        if (!_trace.running()) {
            size_t windows = uintKey(args, "windows=", kTraceWindowsDefault);
            if (windows == 0 || windows > kTraceWindowsMax) {
                windows = kTraceWindowsDefault;
            }
            _traceMem = static_cast<uint8_t*>(malloc(4 * windows));  // ring and held copy, two values per window
            if (_traceMem == nullptr) {
                serialOut().println("RB TRACE on status=no_memory");
                return;
            }
            _trace.begin(_traceMem, _traceMem + 2 * windows, windows, rate, kTraceWindowMs, static_cast<float>(hz));
        } else {
            _trace.setTone(static_cast<float>(hz));
        }
        serialOut().print("RB TRACE on hz=");
        serialOut().print(hz);
        serialOut().print(" win_ms=");
        serialOut().print(kTraceWindowMs);
        serialOut().print(" rate=");
        serialOut().print(rate);
        serialOut().println(" status=ok");
        return;
    }
    if (text_parse::startsWithWordIgnoreCase(args, "hold")) {
        if (!_trace.running()) {
            serialOut().println("RB TRACE hold status=off");
            return;
        }
        const uint32_t ms = uintKey(args, "ms=", 0);
        const size_t n = _trace.hold(ms / kTraceWindowMs);
        serialOut().print("RB TRACE held n=");
        serialOut().print(static_cast<unsigned long>(n));
        serialOut().print(" win_ms=");
        serialOut().print(kTraceWindowMs);
        serialOut().print(" hz=");
        serialOut().print(static_cast<unsigned long>(_trace.toneHz()));
        serialOut().print(" t=");
        serialOut().println(millis());
        return;
    }
    if (text_parse::startsWithWordIgnoreCase(args, "get")) {
        const size_t n = _trace.running() ? _trace.heldCount() : 0;
        for (int field = 0; field < 2; ++field) {
            for (size_t i0 = 0; i0 < n; i0 += kTraceLineValues) {
                serialOut().print(field == 0 ? "RBT bb " : "RBT tone ");
                serialOut().print(static_cast<unsigned long>(i0));
                serialOut().print(' ');
                for (size_t i = i0; i < n && i < i0 + kTraceLineValues; ++i) {
                    printHex(_trace.held(i, field));
                }
                serialOut().println();
            }
        }
        serialOut().print("RB TRACE done n=");
        serialOut().println(static_cast<unsigned long>(n));
        return;
    }
    if (text_parse::startsWithWordIgnoreCase(args, "off")) {
        _trace.end();
        free(_traceMem);
        _traceMem = nullptr;
        serialOut().println("RB TRACE off status=ok");
        return;
    }
    serialOut().println("RB TRACE usage=on hz=<tone> [windows=<n>] | hold [ms=<ms>] | get | off");
}

void Node::handleClipCommand(const char* line) {
    const char* args = text_parse::rest(line, "RB CLIP");
    const uint32_t rate = _audioSource.sampleRateHz() > 0 ? _audioSource.sampleRateHz() : 16000U;
    if (text_parse::startsWithWordIgnoreCase(args, "arm")) {
        uint32_t ms = uintKey(args, "ms=", 1000);
        if (ms == 0 || ms > kClipMsMax) {
            ms = kClipMsMax;
        }
        _clip.end();
        free(_clipMem);
        const size_t samples = static_cast<size_t>(rate) * ms / 1000U;
        _clipMem = static_cast<uint8_t*>(malloc(samples));
        if (_clipMem == nullptr) {
            serialOut().println("RB CLIP arm status=no_memory");
            return;
        }
        _clip.begin(_clipMem, samples);
        serialOut().print("RB CLIP armed samples=");
        serialOut().print(static_cast<unsigned long>(samples));
        serialOut().print(" rate=");
        serialOut().print(rate);
        serialOut().print(" t=");
        serialOut().print(millis());
        serialOut().println(" format=mulaw status=ok");
        return;
    }
    if (text_parse::startsWithWordIgnoreCase(args, "status")) {
        serialOut().print("RB CLIP status len=");
        serialOut().print(static_cast<unsigned long>(_clip.length()));
        serialOut().print(" cap=");
        serialOut().print(static_cast<unsigned long>(_clip.capacity()));
        serialOut().print(" peak=");
        serialOut().print(static_cast<long>(_clip.peak()));
        serialOut().print(" recording=");
        serialOut().print(_clip.recording() ? 1 : 0);
        serialOut().print(" rate=");
        serialOut().println(rate);
        return;
    }
    if (text_parse::startsWithWordIgnoreCase(args, "get")) {
        const uint32_t off = uintKey(args, "off=", 0);
        uint32_t len = uintKey(args, "len=", kClipGetMax);
        if (len > kClipGetMax) {
            len = kClipGetMax;
        }
        char text[4 * ((kClipLineBytes + 2) / 3) + 1];
        size_t sent = 0;
        while (sent < len) {
            const size_t want = len - sent < kClipLineBytes ? len - sent : kClipLineBytes;
            const size_t got = _clip.recording() ? 0 : _clip.read(off + sent, want, text);
            if (got == 0) {
                break;
            }
            serialOut().print("RBC ");
            serialOut().print(static_cast<unsigned long>(off + sent));
            serialOut().print(' ');
            serialOut().println(text);
            sent += got;
        }
        serialOut().print("RB CLIP got off=");
        serialOut().print(off);
        serialOut().print(" len=");
        serialOut().print(static_cast<unsigned long>(sent));
        serialOut().print(" total=");
        serialOut().println(static_cast<unsigned long>(_clip.length()));
        return;
    }
    if (text_parse::startsWithWordIgnoreCase(args, "free")) {
        _clip.end();
        free(_clipMem);
        _clipMem = nullptr;
        serialOut().println("RB CLIP free status=ok");
        return;
    }
    serialOut().println("RB CLIP usage=arm ms=<ms> | status | get off=<byte> len=<bytes> | free");
}
