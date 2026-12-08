/**
 * @file uart_if.cpp
 * @brief UART link interface stub (design D6).
 *
 * Compiles on the host against the mock HAL: no ESP-IDF includes.
 */

#include "uart_if.h"
#include "config.h"
#include "hal/hal.h"

// ─── Lifecycle ───

bool uart_if_init() {
    // TODO(add-xiao-link-manager): keep this call and add the link manager here.
    return obsidian::hal::uart_init(CONFIG_UART_BAUD);
}

void uart_if_poll() {
    // TODO(add-xiao-link-manager): service the link state machine here.
}