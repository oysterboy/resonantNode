#pragma once

#include <stddef.h>
#include <stdint.h>

#include <new>

/*
NodeEventLog

Owns: a ring of the Node's own field events (each call it plays, each valid train it hears and what Behavior decided,
each rest, each move of its note), numbered, stamped with the Node's own clock, kept until they are read or
overwritten.
Does not own: when the events happen or what they mean (Behavior and the Node's loop decide), the radio, the format of
the reply (the Node prints it).

Why: the field timeline needs every node's events with their times. A live stream from seven nodes by radio lost 6-8 of
every 9 frames (2026-12-08), so each node keeps its own log and the gateway asks one node at a time for what is new
(`RB EVENTS <from>`); a reply that is lost is asked for again (tools/bench/fieldtimeline.py).

Pure: no Arduino; host-tested in test/test_node_events.
*/
namespace node_events {

// What happened. The letters go on the wire as they are.
enum class Kind : char {
    Answer = 'A',  // played an answer: hz = its note, ref = the note of the train it answered (0 unknown);
                   // how = a: its own call again, nobody passed it on (BEH-014)
    Idle = 'I',    // played an idle call: hz = its note
    Beat = 'B',    // played a beat of its firefly clock (BEH-013): hz = its note; it answers nobody
    Call = 'C',    // played on an operator's word: hz = its note, how = c: RB CALL, t: the self-test
    Heard = 'H',   // heard a valid train: hz = its lowest bin, how = Behavior's decision (decisionLetter)
    Rest = 'R',    // entered a rest
    Move = 'M',    // its note moved: hz = the new note, how = g(lide) w(ander) s(catter) e(lse: a seed or a reseed)
};

struct Event {
    uint32_t seq = 0;
    uint32_t ms = 0;  // the Node's own clock (timebase::nowMs)
    uint16_t hz = 0;
    uint16_t ref = 0;
    char kind = 0;
    char how = '-';
};

class EventLog {
public:
    EventLog() = default;
    ~EventLog() { delete[] _ring; }
    EventLog(const EventLog&) = delete;
    EventLog& operator=(const EventLog&) = delete;

    // On the heap at begin(): the Node's static RAM is full. False when the allocation failed (the log then stays off).
    bool begin(size_t capacity) {
        delete[] _ring;
        _ring = capacity > 0 ? new (std::nothrow) Event[capacity] : nullptr;
        _capacity = _ring != nullptr ? capacity : 0;
        _next = 1;
        return _ring != nullptr;
    }

    void add(Kind kind, uint32_t ms, uint32_t hz, uint32_t ref = 0, char how = '-') {
        if (_capacity == 0) {
            return;
        }
        Event& e = _ring[(_next - 1) % _capacity];
        e.seq = _next++;
        e.ms = ms;
        e.hz = static_cast<uint16_t>(hz > 0xFFFFU ? 0xFFFFU : hz);
        e.ref = static_cast<uint16_t>(ref > 0xFFFFU ? 0xFFFFU : ref);
        e.kind = static_cast<char>(kind);
        e.how = how;
    }

    // The seq the next event gets; events 1..next()-1 were logged.
    uint32_t next() const { return _next; }
    // The oldest seq still held (next() when empty).
    uint32_t oldest() const { return _next - 1 > _capacity ? _next - _capacity : 1; }
    size_t capacity() const { return _capacity; }

    // Copies up to `max` events from seq `from` on (from below oldest() starts at oldest()); returns how many.
    size_t read(uint32_t from, Event* out, size_t max) const {
        if (_capacity == 0) {
            return 0;
        }
        uint32_t seq = from < oldest() ? oldest() : from;
        size_t n = 0;
        while (seq < _next && n < max) {
            out[n++] = _ring[(seq - 1) % _capacity];
            ++seq;
        }
        return n;
    }

private:
    Event* _ring = nullptr;
    size_t _capacity = 0;
    uint32_t _next = 1;
};

// How a call the node plays is logged, from why Behavior asked for it. Only an answer has a train it answers (ref): a
// beat or a kick logged as an answer made the timeline read one endless chain (drift review 2026-12-20, O1).
struct CallEvent {
    Kind kind = Kind::Answer;
    char how = '-';
    bool answersTrain = false;
};
template <typename Source>
CallEvent callEvent(Source s) {
    switch (s) {
        case Source::Idle:
            return {Kind::Idle, '-', false};
        case Source::Firefly:
            return {Kind::Beat, '-', false};
        case Source::Call:
            return {Kind::Call, 'c', false};
        case Source::SelfTest:
            return {Kind::Call, 't', false};
        case Source::Again:
            return {Kind::Answer, 'a', false};
        default:
            return {Kind::Answer, '-', true};
    }
}

// Behavior's decision on a heard train as one letter: c answer scheduled, o out of reach, y yielded, d declined by
// the level, r resting or the rest it started, b output busy, f refractory, w an answer already waiting, s
// self-suppressed; the firefly clock (BEH-013): u woke it, p advanced it, j it took the heard beat, x the dark;
// - anything else.
template <typename Decision>
char decisionLetter(Decision d) {
    switch (d) {
        case Decision::ConsumedPattern:
            return 'c';
        case Decision::OutOfReach:
            return 'o';
        case Decision::Yielded:
            return 'y';
        case Decision::DeclinedByLevel:
            return 'd';
        case Decision::Resting:
        case Decision::RestLevel:
            return 'r';
        case Decision::OutputBusy:
            return 'b';
        case Decision::RefractoryAfterEmit:
            return 'f';
        case Decision::AlreadyScheduled:
            return 'w';
        case Decision::SelfSuppressed:
            return 's';
        case Decision::ClockWoken:
            return 'u';
        case Decision::ClockAdvanced:
            return 'p';
        case Decision::ClockAligned:
            return 'j';
        case Decision::ClockDark:
            return 'x';
        default:
            return '-';
    }
}

}  // namespace node_events
