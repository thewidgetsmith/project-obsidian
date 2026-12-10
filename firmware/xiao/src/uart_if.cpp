/**
 * @file uart_if.cpp
 * @brief UART link transport: protocol framing over the link UART (design D1).
 *
 * All hardware access goes through obsidian::hal so this module links against
 * the mock in the host unit tests.
 */
#include "uart_if.h"

#include <cstring>

#include "config.h"
#include "hal/hal.h"

using namespace obsidian;

// ─── Module state ───

namespace {
protocol_parser_t g_parser;  ///< Frame parser, reset by uart_if_init()
uint32_t g_last_byte_ms = 0; ///< Time the last received byte arrived
uint16_t g_errors = 0;       ///< Discarded frames, saturates at 0xFFFF
} // namespace

// ─── Public API ───

bool uart_if_init() {
    protocol_parser_init(&g_parser);
    g_last_byte_ms = 0;
    g_errors = 0;
    return hal::uart_init(CONFIG_UART_BAUD);
}

bool uart_if_receive(uart_frame_t* out) {
    // A partial frame that has been silent for a whole inter-byte timeout is
    // discarded before anything else is read.
    if (protocol_parser_busy(&g_parser) &&
        (hal::now_ms() - g_last_byte_ms) >= PROTOCOL_INTERBYTE_TIMEOUT_MS) {
        protocol_parser_timeout(&g_parser);
        if (g_errors < 0xFFFFU) {
            g_errors++;
        }
    }

    uint8_t b = 0;
    while (hal::uart_read(&b, 1, 0) == 1) {
        g_last_byte_ms = hal::now_ms();
        const protocol_parse_result_t result = protocol_parse_byte(&g_parser, b);
        if (result == PROTOCOL_PARSE_FRAME_READY) {
            out->cmd = protocol_frame_cmd(&g_parser);
            out->len = protocol_frame_len(&g_parser);
            memcpy(out->payload, protocol_frame_payload(&g_parser), out->len);
            return true;
        }
        if (result == PROTOCOL_PARSE_ERROR && g_errors < 0xFFFFU) {
            g_errors++;
        }
    }
    return false;
}

bool uart_if_send(uint8_t cmd, const uint8_t* payload, uint8_t len) {
    uint8_t frame[PROTOCOL_MAX_FRAME];
    const size_t wire = protocol_build_frame(cmd, payload, len, frame, sizeof(frame));
    if (wire == 0) {
        return false;
    }
    return hal::uart_write(frame, wire) == wire;
}

uint16_t uart_if_error_count() {
    return g_errors;
}
