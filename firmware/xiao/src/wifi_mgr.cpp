/**
 * @file wifi_mgr.cpp
 * @brief Wi-Fi manager stub (design D6).
 *
 * Compiles on the host against the mock HAL: no ESP-IDF includes.
 */

#include "wifi_mgr.h"

// ─── Lifecycle ───

bool wifi_mgr_init() {
    // TODO(add-wifi-server): start Wi-Fi / AP setup here.
    return true;
}

void wifi_mgr_poll() {
    // TODO(add-wifi-server): service the Wi-Fi state machine here.
}