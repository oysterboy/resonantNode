#include "NodeNet.h"

#if !defined(ANALYZER_MODE) && !defined(EMITTER_MODE) && defined(ARDUINO_ARCH_ESP32)

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <string.h>

#include <new>

#include "../app/TimeBase.h"
#include "../app/TimingUtils.h"

namespace {

struct RawFrame {
    uint8_t mac[6];
    uint8_t len;
    uint8_t data[net::kMaxFrameBytes];
};

constexpr int kQueueDepth = 32;  // a gateway takes the replies of every node at once
QueueHandle_t gRxQueue = nullptr;
volatile uint32_t gRxQueueFull = 0;
volatile uint32_t gTxFailed = 0;
const uint8_t kBroadcast[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

// WiFi task: copy only.
void onReceive(const uint8_t* mac, const uint8_t* data, int len) {
    if (gRxQueue == nullptr || mac == nullptr || data == nullptr || len <= 0 ||
        len > static_cast<int>(net::kMaxFrameBytes)) {
        return;
    }
    RawFrame raw;
    memcpy(raw.mac, mac, 6);
    raw.len = static_cast<uint8_t>(len);
    memcpy(raw.data, data, static_cast<size_t>(len));
    if (xQueueSend(gRxQueue, &raw, 0) != pdTRUE) {
        ++gRxQueueFull;
    }
}

void onSent(const uint8_t*, esp_now_send_status_t status) {
    if (status != ESP_NOW_SEND_SUCCESS) {
        ++gTxFailed;
    }
}

}  // namespace

bool NodeNet::begin() {
    if (_started) {
        return true;
    }
    // A random first seq (critique D1.3): the peers' duplicate filter keeps this node's last seq across its reboot;
    // counting from 1 again would drop the one command of the new life whose seq equals it.
    _nextSeq = static_cast<uint16_t>(esp_random());
    if (_nextSeq == 0) {
        _nextSeq = 1;
    }
    gRxQueue = xQueueCreate(kQueueDepth, sizeof(RawFrame));
    _outbox = new (std::nothrow) RingQueue<Outgoing, kOutbox>();
    if (gRxQueue == nullptr || _outbox == nullptr) {
        return false;
    }
    // The radio's state from code alone, not from flash: the gateway E0 stopped receiving on 2026-12-17 with its
    // counters sane and only a reset brought it back (bench/sessions/2026-12-11-room-reach/notes.md, "Gateway hang
    // code read"). No stored WiFi config, no reconnect of its own, no modem sleep between frames.
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(false);
    WiFi.disconnect();
    esp_wifi_set_ps(WIFI_PS_NONE);
    // A fixed channel without an access point.
    esp_wifi_set_promiscuous(true);
    esp_wifi_set_channel(NET_CHANNEL, WIFI_SECOND_CHAN_NONE);
    esp_wifi_set_promiscuous(false);
    if (esp_now_init() != ESP_OK) {
        return false;
    }
    esp_now_register_recv_cb(onReceive);
    esp_now_register_send_cb(onSent);
    if (!ensurePeer(kBroadcast)) {
        return false;
    }
    _started = true;
    return true;
}

void NodeNet::flush(unsigned long maxMs) {
    const unsigned long startMs = timebase::nowMs();
    while (_started && _outbox != nullptr && !_outbox->empty() &&
           !timing::elapsedSince(timebase::nowMs(), startMs, maxMs)) {
        service(timebase::nowMs());
        delay(2);
    }
    delay(20);  // the last frame's transmission
}

void NodeNet::restoreChannel() {
    WiFi.disconnect();
    esp_wifi_set_ps(WIFI_PS_NONE);  // as begin(): the OTA join may have left modem sleep on
    esp_wifi_set_promiscuous(true);
    esp_wifi_set_channel(NET_CHANNEL, WIFI_SECOND_CHAN_NONE);
    esp_wifi_set_promiscuous(false);
}

uint8_t NodeNet::radioChannel() const {
    uint8_t primary = 0;
    wifi_second_chan_t second = WIFI_SECOND_CHAN_NONE;
    if (esp_wifi_get_channel(&primary, &second) != ESP_OK) {
        return 0;
    }
    return primary;
}

bool NodeNet::ensurePeer(const uint8_t mac[6]) {
    if (esp_now_is_peer_exist(mac)) {
        return true;
    }
    esp_now_peer_info_t peer = {};
    memcpy(peer.peer_addr, mac, 6);
    peer.channel = 0;  // the current channel
    peer.encrypt = false;
    return esp_now_add_peer(&peer) == ESP_OK;
}

bool NodeNet::enqueue(const uint8_t mac[6], const net::Frame& frame, unsigned long notBeforeMs) {
    if (_outbox == nullptr) {
        return false;
    }
    Outgoing* o = _outbox->emplace();
    if (o == nullptr) {
        ++_stats.txOutboxFull;
        return false;
    }
    memcpy(o->mac, mac, 6);
    o->notBeforeMs = notBeforeMs;
    o->frame = frame;
    return true;
}

void NodeNet::service(unsigned long nowMs) {
    if (!_started || _outbox == nullptr || _outbox->empty() || nowMs - _lastTxMs < kTxSpacingMs) {
        return;
    }
    Outgoing& o = _outbox->front();
    if (o.notBeforeMs != 0 && timing::beforeDeadline(nowMs, o.notBeforeMs)) {
        return;
    }
    // The slot stays valid until the next emplace(), which only enqueue() does.
    _outbox->popFront();
    _lastTxMs = nowMs;
    uint8_t buf[net::kMaxFrameBytes];
    const size_t len = net::encode(o.frame, buf, sizeof(buf));
    if (len == 0 || !ensurePeer(o.mac)) {
        ++_stats.txFailed;
        return;
    }
    ++_stats.txFrames;
    if (esp_now_send(o.mac, buf, len) != ESP_OK) {
        ++_stats.txFailed;
    }
}

bool NodeNet::sendLog(const char* myName, const char* text, size_t len) {
    if (!_started) {
        return false;
    }
    net::Frame frame;
    frame.type = net::FrameType::Log;
    frame.netId = NET_ID;
    frame.seq = _nextSeq++;  // the command count: one sender's seqs stay distinct
    if (_nextSeq == 0) {
        _nextSeq = 1;
    }
    net::setTarget(frame, myName);
    net::setText(frame, text, len);
    return enqueue(kBroadcast, frame);
}

uint16_t NodeNet::sendCommand(const char* target, const char* text) {
    net::Frame frame;
    frame.type = net::FrameType::Command;
    frame.netId = NET_ID;
    frame.seq = _nextSeq++;
    if (_nextSeq == 0) {
        _nextSeq = 1;
    }
    net::setTarget(frame, target);
    net::setText(frame, text, strlen(text));
    if (!_started) {
        return frame.seq;
    }
    int queued = 0;
    const unsigned long now = timebase::nowMs();
    for (int i = 0; i < net::CommandCopies::kCount; ++i) {
        queued += enqueue(kBroadcast, frame, _copies.nextAt(now, i == 0)) ? 1 : 0;
    }
    return queued > 0 ? frame.seq : 0;  // 0: the outbox was full, nothing went (review 12.0 L19)
}

bool NodeNet::sendReply(const uint8_t mac[6], uint16_t seq, uint8_t part, bool last, const char* myName,
                        const char* text, size_t len) {
    if (!_started) {
        return false;
    }
    net::Frame frame;
    frame.type = net::FrameType::Reply;
    frame.netId = NET_ID;
    frame.seq = seq;
    frame.part = part;
    frame.last = last;
    net::setTarget(frame, myName);
    net::setText(frame, text, len);
    // The first part goes at once, the rest kReplySpacingMs apart.
    const unsigned long now = timebase::nowMs();
    unsigned long at = 0;
    if (part > 0) {
        at = _lastReplyAtMs + kReplySpacingMs;
        if (timing::beforeDeadline(at, now)) {
            at = now;
        }
        if (at == 0) {
            at = 1;
        }
    } else {
        _lastReplyAtMs = now;
    }
    if (part > 0) {
        _lastReplyAtMs = at;
    }
    return enqueue(mac, frame, at);
}

bool NodeNet::poll(Received& out) {
    _stats.rxQueueFull = gRxQueueFull;
    _stats.txFailed += gTxFailed;
    gTxFailed = 0;
    if (gRxQueue == nullptr) {
        return false;
    }
    RawFrame raw;
    while (xQueueReceive(gRxQueue, &raw, 0) == pdTRUE) {
        ++_stats.rxFrames;
        net::Frame frame;
        if (!net::decode(raw.data, raw.len, frame) || frame.netId != NET_ID) {
            ++_stats.rxRejected;
            continue;
        }
        // Commands repeat (net::CommandCopies); replies are unicast and do not.
        if (frame.type == net::FrameType::Command && !_filter.accept(raw.mac, frame.seq)) {
            ++_stats.rxRejected;
            continue;
        }
        memcpy(out.mac, raw.mac, 6);
        out.frame = frame;
        return true;
    }
    return false;
}


#endif
