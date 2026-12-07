/**
 * @file uart_if.h
 * @brief UART link interface module stub: command handling and telemetry
 *        transmission over the UART link, to be implemented by the
 *        add-atmega-command-handler change.
 *
 * Free functions in the global namespace. No heap, no floats, no `std::`.
 */
#ifndef UART_IF_H
#define UART_IF_H

#include <stdbool.h>

/**
 * @brief Initialize the UART link interface.
 *
 * @return true — stub; the real implementation will configure the UART.
 */
bool uart_if_init();

/**
 * @brief Poll the UART link for incoming commands and outgoing telemetry.
 *
 * No-op stub; the real implementation will dispatch commands.
 */
void uart_if_poll();

#endif // UART_IF_H
