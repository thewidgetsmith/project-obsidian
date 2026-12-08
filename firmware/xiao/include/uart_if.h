/**
 * @file uart_if.h
 * @brief UART link interface stub for the XIAO ESP32-S3 firmware (design D6).
 *
 * Placeholder until `add-xiao-link-manager` implements the real behaviour.
 */

#ifndef UART_IF_H
#define UART_IF_H

// ─── Lifecycle ───

/**
 * @brief Initialise the UART link at CONFIG_UART_BAUD.
 * @return true on success; false if the HAL rejected the setup.
 */
bool uart_if_init();

/**
 * @brief Service the UART link. Does nothing yet.
 */
void uart_if_poll();

#endif // UART_IF_H