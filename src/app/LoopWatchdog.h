#pragma once

#include <esp_task_wdt.h>
#include <stdint.h>

/*
LoopWatchdog

Owns: the task watchdog on the Arduino loop task, so a loop that stops for longer than kTimeoutS resets the board.
Does not own: what the loop does, or the OTA reboot deadline (FirmwareOta.h, which covers a new image's first 60 s).

Why: a stripboard node browned out on USB power alone (2026-12-08, R6) stalled without resetting, and its I2S DMA
kept replaying the last buffers, an idle call stuck as an endless tone until the power was cut
(bench/sessions/2026-12-08-nodecheck-one-r6/notes.md). After the reset the stored params and the light come back as at
any boot. The timeout sits above the Node's longest normal block (SELFTEST, a few seconds); the OTA's waits (the
WiFi join, up to 20 s, and the download) feed it themselves.
*/
namespace loop_watchdog {

constexpr uint32_t kTimeoutS = 15;

// Reconfigures the task watchdog the framework started (IDF 4.4 keeps one; init with it running reconfigures it) to
// kTimeoutS with a reset, and subscribes the calling task (the loop task, when called from setup()).
inline bool begin() {
    if (esp_task_wdt_init(kTimeoutS, true) != ESP_OK) {
        return false;
    }
    return esp_task_wdt_add(nullptr) == ESP_OK;
}

// From the loop, and from inside a long wait. A task that is not subscribed gets ESP_ERR_NOT_FOUND and nothing else,
// so code shared with the other modes may call it.
inline void feed() {
    esp_task_wdt_reset();
}

}  // namespace loop_watchdog
