/**
 * @file web_ctl.h
 * @brief Web control state: controller slot, command storage and events
 *        (design D3).
 *
 * Free functions in the global namespace, prefixed by module.
 */
#ifndef WEB_CTL_H
#define WEB_CTL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// ─── Public API ───

/**
 * @brief Reset all control state: slot, command, events and counters.
 *
 * Called once from the main loop at startup.
 */
void web_ctl_init();

/**
 * @brief Claim the controller slot for a newly opened WebSocket.
 * @param fd    Socket file descriptor of the new client.
 * @param now_ms Current time in milliseconds.
 * @return true when the slot was granted, false when it was refused because
 *         another client already holds it.
 */
bool web_ctl_on_open(int fd, uint32_t now_ms);

/**
 * @brief Store one command frame received from a WebSocket.
 * @param fd     Socket file descriptor the frame arrived on.
 * @param text   Frame text; need not be NUL-terminated.
 * @param len    Length of `text` in bytes.
 * @param now_ms Current time in milliseconds.
 *
 * Frames from a socket that does not hold the slot are ignored.
 */
void web_ctl_on_frame(int fd, const char* text, size_t len, uint32_t now_ms);

/**
 * @brief Release the controller slot when a WebSocket closes.
 * @param fd Socket file descriptor that closed.
 */
void web_ctl_on_close(int fd);

/**
 * @brief Read the controller slot's socket descriptor.
 * @return The slot's fd, or -1 when no controller is connected.
 */
int web_ctl_controller_fd();

/**
 * @brief Number of frames with an unknown verb since the last init.
 * @return Unknown-verb count (saturates at 0xFFFF).
 */
uint16_t web_ctl_unknown_count();

/**
 * @brief Number of malformed frames since the last init.
 * @return Bad-frame count (saturates at 0xFFFF).
 */
uint16_t web_ctl_bad_count();

/**
 * @brief Run one control cycle: emit events and apply the latest command.
 * @param now_ms Current time in milliseconds.
 *
 * Main loop only.
 */
void web_ctl_poll(uint32_t now_ms);

#endif // WEB_CTL_H