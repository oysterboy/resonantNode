#include "NetGateway.h"

#include <string.h>

#include "../app/SerialOut.h"
#include "../app/TimeBase.h"

void NetGateway::begin() {
    _openReply = Reply();
    _openReplyActive = false;
    _joiner.reset();
}

void NetGateway::Reply::send(bool last) {
    net->sendReply(mac, seq, part++, last, name, held, heldLen);
    heldLen = 0;
}

void NetGateway::Reply::tee(void* ctx, const uint8_t* data, size_t len) {
    Reply& r = *static_cast<Reply*>(ctx);
    for (size_t i = 0; i < len; ++i) {
        const char ch = static_cast<char>(data[i]);
        if (ch == '\r') {
            continue;
        }
        if (r.heldLen == sizeof(r.held)) {
            r.send(false);
        }
        r.held[r.heldLen++] = ch == '\n' ? net::kLineEnd : ch;
    }
}

void NetGateway::openReply(const uint8_t mac[6], uint16_t seq, const char* name) {
    // A new command ends a reply still open (its output stops here).
    closeOpenReply();
    _openReply = Reply();
    _openReply.net = &_net;
    memcpy(_openReply.mac, mac, 6);
    _openReply.seq = seq;
    _openReply.name = name;
    serialOut().setTee(&Reply::tee, &_openReply);  // flushes first: what came before still reaches the mirror
    _replyTeeOn = true;
    _mirror.cut();
}

void NetGateway::endReply() {
    serialOut().setTee(nullptr, nullptr);
    _replyTeeOn = false;
    _mirror.cut();
    _openReply.send(true);
}

void NetGateway::setLogMirror(const char* myName, uint32_t linesPerSec) {
    _mirrorName = myName;
    _mirror.setRate(linesPerSec);
    serialOut().setMirror(linesPerSec > 0 ? &NetGateway::mirrorTee : nullptr, this);
}

void NetGateway::mirrorTee(void* ctx, const uint8_t* data, size_t len) {
    NetGateway& g = *static_cast<NetGateway*>(ctx);
    if (g._replyTeeOn || !g._net.started()) {
        return;
    }
    g._mirror.feed(data, len, timebase::nowMs(), [&](const char* line, size_t n) {
        if (!g._net.sendLog(g._mirrorName, line, n)) {
            ++g._mirrorOutboxFull;
        }
    });
}

void NetGateway::commandSent(const char* target, uint16_t seq, unsigned long nowMs) {
    if (strcmp(target, "*") == 0) {
        _tally.sent(seq, nowMs);
    }
}

void NetGateway::service(unsigned long nowMs) {
    bool first = true;
    _tally.service(
        nowMs,
        [&](uint16_t seq, unsigned answered, unsigned known) {
            serialOut().print("NET all seq=");
            serialOut().print(seq);
            serialOut().print(" answered=");
            serialOut().print(answered);
            serialOut().print(" known=");
            serialOut().print(known);
            first = true;
        },
        [&](const char* name) {
            serialOut().print(first ? " missing=" : ",");
            serialOut().print(name);
            first = false;
        },
        [&]() { serialOut().println(); });
}

void NetGateway::handleLogFrame(const net::Frame& f) {
    _tally.heard(f.target);
    serialOut().print("NET log from=");
    serialOut().print(f.target);
    serialOut().print(' ');
    serialOut().write(reinterpret_cast<const uint8_t*>(f.text), f.textLen);
    serialOut().println();
}

void NetGateway::closeOpenReply() {
    if (!_openReplyActive) {
        return;
    }
    endReply();
    _openReplyActive = false;
}

NetGateway::ReplyScope::ReplyScope(NetGateway& gateway, const uint8_t mac[6], uint16_t seq, const char* name)
    : _gateway(gateway) {
    _gateway.openReply(mac, seq, name);
}

NetGateway::ReplyScope::~ReplyScope() {
    if (_keepOpen) {
        _gateway._openReplyActive = true;  // the self-test reports over the next seconds
        return;
    }
    _gateway.endReply();
}

void NetGateway::handleReplyFrame(const net::Frame& f) {
    _tally.reply(f.target, f.seq);
    const auto head = [](const char* name, uint16_t seq) {
        serialOut().print("NET reply from=");
        serialOut().print(name);
        serialOut().print(" seq=");
        serialOut().print(seq);
    };
    _joiner.feed(
        f,
        [&](const char* name, uint16_t seq, uint8_t part, bool gap, const char* line, size_t n) {
            head(name, seq);
            serialOut().print(" part=");
            serialOut().print(static_cast<unsigned>(part));
            serialOut().print(gap ? " gap=1 " : " ");
            serialOut().write(reinterpret_cast<const uint8_t*>(line), n);
            serialOut().println();
        },
        [&](const char* name, uint16_t seq, unsigned parts, unsigned missing) {
            head(name, seq);
            serialOut().print(" done parts=");
            serialOut().print(parts);
            if (missing > 0) {
                serialOut().print(" missing=");
                serialOut().print(missing);
            }
            serialOut().println();
        });
}
