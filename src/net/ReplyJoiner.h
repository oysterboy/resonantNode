#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include <new>

#include "NetFrame.h"

/*
ReplyJoiner

The gateway's reassembly of the other nodes' replies: frames in, whole lines out, one slot per replying node (by name).
A frame that arrives twice (the radio resends a unicast frame whose acknowledgement was lost) is dropped. A lost frame
is counted, and both pieces of the line it cut come out marked as a gap, never as plausible whole lines.

Owns: the slots, the part count, the gap marks. Does not: print (NetGateway) or receive (NodeNet).
Pure, host-tested in test/test_net_frame.
*/
namespace net {

class ReplyJoiner {
public:
    // maxSlots: how many nodes' replies can interleave without cutting each other. A slot is ~2.6 KB on the heap, made
    // when a node first replies, so a high limit costs nothing until that many nodes answer.
    explicit ReplyJoiner(size_t maxSlots)
        : _maxSlots(maxSlots) {}
    ~ReplyJoiner() {
        for (size_t i = 0; i < _count; ++i) {
            delete _slots[i];
        }
        delete[] _slots;
    }
    ReplyJoiner(const ReplyJoiner&) = delete;
    ReplyJoiner& operator=(const ReplyJoiner&) = delete;

    // Forgets every reply; the slots stay allocated.
    void reset() {
        for (size_t i = 0; i < _count; ++i) {
            _slots[i]->start("", 0);
            _slots[i]->done = true;
        }
        _next = 0;
    }

    // line(name, seq, part, gap, text, len) for every line that is complete (or cut: gap), then
    // done(name, seq, parts, missing) on the reply's last frame.
    template <typename Line, typename Done>
    void feed(const Frame& f, Line line, Done done) {
        Slot* found = slotFor(f.target, f.seq, line);
        if (found == nullptr) {
            return;
        }
        Slot& s = *found;
        // The part number is 8 bits and wraps; more than half the range ahead means behind.
        const uint8_t ahead = static_cast<uint8_t>(f.part - static_cast<uint8_t>(s.parts));
        if (ahead >= 128U) {
            return;  // handled already
        }
        if (ahead > 0) {
            s.missing += ahead;
            s.flushCut(line);
            s.tailCut = true;
        }
        s.parts += ahead + 1U;
        s.joiner.feed(f.text, f.textLen, f.last, [&](const char* text, size_t len) {
            line(s.name, s.seq, f.part, s.tailCut, text, len);
            s.tailCut = false;
        });
        if (f.last) {
            s.done = true;
            done(s.name, s.seq, s.parts, s.missing);
        }
    }

private:
    struct Slot {
        char name[kTargetLen + 1] = {};
        uint16_t seq = 0;
        unsigned parts = 0;  // up to and including the last one handled, the lost ones counted
        unsigned missing = 0;
        bool tailCut = false;  // the next line may have lost its start
        bool done = true;
        LineJoiner<2560> joiner;

        void start(const char* newName, uint16_t newSeq) {
            strncpy(name, newName, kTargetLen);
            name[kTargetLen] = '\0';
            seq = newSeq;
            parts = 0;
            missing = 0;
            tailCut = false;
            done = false;
            joiner.reset();
        }
        template <typename Line>
        void flushCut(Line line) {
            joiner.flush([&](const char* text, size_t len) {
                line(name, seq, static_cast<uint8_t>(parts > 0 ? parts - 1U : 0U), true, text, len);
            });
        }
    };

    template <typename Line>
    Slot* slotFor(const char* name, uint16_t seq, Line line) {
        for (size_t i = 0; i < _count; ++i) {
            if (strcmp(_slots[i]->name, name) == 0) {
                if (_slots[i]->seq != seq) {
                    _slots[i]->flushCut(line);  // the last frame of the reply before was lost
                    _slots[i]->start(name, seq);
                }
                return _slots[i];
            }
        }
        Slot* s = newSlot();
        if (s == nullptr) {
            s = takeSlot(line);
        }
        if (s != nullptr) {
            s->start(name, seq);
        }
        return s;
    }

    Slot* newSlot() {
        if (_slots == nullptr) {
            _slots = new (std::nothrow) Slot*[_maxSlots]();
        }
        if (_slots == nullptr || _count == _maxSlots) {
            return nullptr;
        }
        Slot* s = new (std::nothrow) Slot();
        if (s != nullptr) {
            _slots[_count++] = s;
        }
        return s;
    }

    // Every slot is in use (or the heap is out): a finished reply's first, else the next in turn, its line cut.
    template <typename Line>
    Slot* takeSlot(Line line) {
        if (_count == 0) {
            return nullptr;
        }
        size_t pick = _next % _count;
        for (size_t k = 0; k < _count; ++k) {
            const size_t i = (_next + k) % _count;
            if (_slots[i]->done) {
                pick = i;
                break;
            }
        }
        _next = (pick + 1U) % _count;
        _slots[pick]->flushCut(line);
        return _slots[pick];
    }

    const size_t _maxSlots;
    Slot** _slots = nullptr;
    size_t _count = 0;
    size_t _next = 0;
};

}  // namespace net
