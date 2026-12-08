/**
 * @file uart_if.h
 * @brief UART link transport: protocol framing over the link UART shared with
 *        the debug log port.
 *
 * Free functions in the global namespace. No heap, no floats, no `std::`.
 */
#ifndef UART_IF_H
#define UART_IF_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "protocol.h"

// ─── Types ───

/** @brief One received frame: its command ID, payload length and payload. */
typedef struct {
    uint8_t cmd;                           ///< Command ID
    uint8_t len;                           ///< Payload length, 0..PROTOCOL_MAX_PAYLOAD
    uint8_t payload[PROTOCOL_MAX_PAYLOAD]; ///< Payload bytes
} uart_frame_t;

// ─── Public API ───

/**
 * @brief Initialize the transport: reset the frame parser and the error count.
 *
 * Does not open the link UART — `app_init()` already did.
 *
 * @return true.
 */
bool uart_if_init();

/**
 * @brief Receive one frame, non-blocking.
 *
 * Reads one byte at a time until a frame is ready or no byte is waiting, so
 * bytes that follow a frame stay in the UART buffer for the next call. A
 * partial frame older than PROTOCOL_INTERBYTE_TIMEOUT_MS is discarded and
 * counted as an error.
 *
 * @param out Destination for the received frame; untouched when returning false.
 * @return true when a frame was received.
 */
bool uart_if_receive(uart_frame_t* out);

/**
 * @brief Send one frame over the link UART.
 * @param cmd     Command ID.
 * @param payload Payload bytes (may be NULL when len is 0).
 * @param len     Payload length, 0..PROTOCOL_MAX_PAYLOAD.
 * @return false when the frame could not be built.
 */
bool uart_if_send(uint8_t cmd, const uint8_t* payload, uint8_t len);

/**
 * @brief Frames discarded since uart_if_init(): parse errors and inter-byte
 *        timeouts. Saturates at 0xFFFF.
 * @return The error count.
 */
uint16_t uart_if_error_count();

#endif // UART_IF_H
