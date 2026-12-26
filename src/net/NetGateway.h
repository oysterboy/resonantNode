#pragma once

#include <stddef.h>
#include <stdint.h>

#include "NetFrame.h"
#include "NodeNet.h"
#include "ReplyJoiner.h"
#include "ReplyTally.h"

/*
NetGateway (docs/refactors/archive/node-split.md; in src/net/ so the echo modes link it too)

The text layer of the radio on the Node (PAR-013): the reply of a
remote command run here (the console tee, cut into reply frames) and, on the
gateway node, the reassembly of other nodes' replies into whole printed lines.
Owns what used to be file-scope state in ResonantNodeNet.cpp; the Node keeps
the command handling (which runs its own command path) and NodeNet the
transport. Interim: VEKTOR replaces this layer, NodeNet stays
(docs/decisions/2026-10-25-vektor-replaces-net.md).
*/
class NetGateway {
public:
    // joinSlots: how many nodes' replies may interleave (ReplyJoiner, ~2.6 KB of heap each when used). The default is
    // what a Node or echo board can spare beside its audio; the bare gateway passes room for the whole field.
    explicit NetGateway(NodeNet& net, size_t joinSlots = 5)
        : _net(net),
          _joiner(joinSlots) {}

    NetGateway(const NetGateway&) = delete;
    NetGateway& operator=(const NetGateway&) = delete;

    // Boot: no reply open, the join slots empty (kept allocated once they are).
    void begin();

    // The reply of one remote command, as a scoped guard: from construction
    // every printed line is teed into reply frames (a reply still open is
    // closed first); on destruction the tee ends and the last frame goes out,
    // unless keepOpen() handed the reply on to closeOpenReply().
    class ReplyScope {
    public:
        ReplyScope(NetGateway& gateway, const uint8_t mac[6], uint16_t seq, const char* name);
        ~ReplyScope();
        ReplyScope(const ReplyScope&) = delete;
        ReplyScope& operator=(const ReplyScope&) = delete;
        // A command that runs on after its call returns (SELFTEST) keeps its
        // reply open; the Node closes it with closeOpenReply() when done.
        void keepOpen() { _keepOpen = true; }

    private:
        NetGateway& _gateway;
        bool _keepOpen = false;
    };

    bool replyOpen() const { return _openReplyActive; }
    // Ends an open reply: the tee stops, the last frame goes out.
    void closeOpenReply();

    // Gateway side: one reply frame from another node, printed as whole
    // "NET reply from=..." lines, then "... done parts=N" on its last frame.
    void handleReplyFrame(const net::Frame& frame);

    // Gateway side: a command went out; one to all ("*") is counted. service() prints what came of it once the wait is
    // over: "NET all seq=N answered=A known=K missing=R7,R12" (no missing= when every known node answered).
    void commandSent(const char* target, uint16_t seq, unsigned long nowMs);
    void service(unsigned long nowMs);

    // The log mirror (node.radio_log, decisions/2026-11-05-radio-log-mirror.md): every console line this node
    // prints, outside a remote command's reply, also goes out as a Log frame, at most linesPerSec; 0 is off.
    void setLogMirror(const char* myName, uint32_t linesPerSec);
    uint32_t logSent() const { return _mirror.sent(); }
    uint32_t logDropped() const { return _mirror.dropped() + _mirrorOutboxFull; }
    // Gateway side: another node's Log frame, printed as "NET log from=<name> <line>".
    void handleLogFrame(const net::Frame& frame);

private:
    // The reply of one remote command is everything it prints, as a byte stream
    // cut into frames: a newline travels as net::kLineEnd, a long line (RB STATUS)
    // runs on into the next frame, and the console's 1 KB flushes of one line join
    // up again. A frame is held until the next one fills, so the last frame carries
    // the "last" flag. The gateway's ReplyJoiner makes whole lines of them.
    struct Reply {
        NodeNet* net = nullptr;
        uint8_t mac[6] = {};
        uint16_t seq = 0;
        const char* name = nullptr;
        uint8_t part = 0;
        char held[net::kMaxText];
        size_t heldLen = 0;

        void send(bool last);
        static void tee(void* ctx, const uint8_t* data, size_t len);
    };

    void openReply(const uint8_t mac[6], uint16_t seq, const char* name);
    void endReply();

    static void mirrorTee(void* ctx, const uint8_t* data, size_t len);

    NodeNet& _net;
    Reply _openReply;
    bool _openReplyActive = false;
    bool _replyTeeOn = false;  // a reply owns the console: its lines go back as the reply, not to the log
    net::LogMirror _mirror;
    const char* _mirrorName = nullptr;
    uint32_t _mirrorOutboxFull = 0;
    net::ReplyJoiner _joiner;  // the gateway's reassembly of other nodes' replies
    net::ReplyTally _tally;  // who answered a command to all
};
