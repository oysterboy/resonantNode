#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "NetFrame.h"

/*
ReplyTally

Which nodes answered a command sent to all (`NET *`). A broadcast has no acknowledgement, so a node that missed it looks
like one that was never there; every node answers every command, so the missing answers name the nodes to ask again
(far nodes missed commands to all, 2026-12-17, bench/sessions/2026-12-11-room-reach). "Known" is every node heard since
boot, by a reply or a log line: right after a boot the count says it, not the names.

Owns: the names heard, the open tallies and their wait. Does not: send, print or repeat anything (NetGateway prints;
the operator or the tool sends again, a repeat of its own could sound a node twice).
Pure, host-tested in test/test_net_frame.
*/
namespace net {

class ReplyTally {
public:
    static constexpr size_t kNodes = 20;  // above the installation's 16
    static constexpr size_t kOpen = 8;
    // A node answers within a second also when the command blocks it (RB rebase, PARAM SAVE); the first frame counts,
    // however long the reply is.
    static constexpr uint32_t kWaitMs = 3000;

    void heard(const char* name) { indexOf(name); }

    // A command went to all. With kOpen tallies open the oldest is forgotten: that many commands in kWaitMs is a burst.
    void sent(uint16_t seq, uint32_t nowMs) {
        Open& o = _open[_next];
        _next = (_next + 1) % kOpen;
        o.active = true;
        o.seq = seq;
        o.sentMs = nowMs;
        o.answered = 0;
    }

    void reply(const char* name, uint16_t seq) {
        const size_t i = indexOf(name);
        for (size_t k = 0; k < kOpen; ++k) {
            if (_open[k].active && _open[k].seq == seq && i < kNodes) {
                _open[k].answered |= 1UL << i;
            }
        }
    }

    // report(seq, answered, known) for every tally whose wait is over, oldest first, then missing(name) per node that
    // is known and did not answer, then end().
    template <typename Report, typename Missing, typename End>
    void service(uint32_t nowMs, Report report, Missing missing, End end) {
        for (size_t n = 0; n < kOpen; ++n) {
            Open& o = _open[(_next + n) % kOpen];
            if (!o.active || nowMs - o.sentMs < kWaitMs) {
                continue;
            }
            o.active = false;
            unsigned answered = 0;
            for (size_t i = 0; i < _count; ++i) {
                answered += (o.answered >> i) & 1U;
            }
            report(o.seq, answered, static_cast<unsigned>(_count));
            for (size_t i = 0; i < _count; ++i) {
                if (((o.answered >> i) & 1U) == 0) {
                    missing(static_cast<const char*>(_names[i]));
                }
            }
            end();
        }
    }

private:
    struct Open {
        bool active;
        uint16_t seq;
        uint32_t sentMs;
        uint32_t answered;  // a bit per known node
    };

    // The node's place, a new one when it was never heard; kNodes when the table is full.
    size_t indexOf(const char* name) {
        for (size_t i = 0; i < _count; ++i) {
            if (strncmp(_names[i], name, kTargetLen) == 0) {
                return i;
            }
        }
        if (_count == kNodes) {
            return kNodes;
        }
        strncpy(_names[_count], name, kTargetLen);
        return _count++;
    }

    char _names[kNodes][kTargetLen + 1] = {};
    size_t _count = 0;
    Open _open[kOpen] = {};
    size_t _next = 0;
};

}  // namespace net
