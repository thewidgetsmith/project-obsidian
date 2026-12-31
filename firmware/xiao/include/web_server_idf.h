/**
 * @file web_server_idf.h
 * @brief Host-safe adapter API for the HTTP web server (design D4).
 *
 * Declared in the global namespace; implemented in `src/web_server_idf.cpp`
 * behind `#ifdef ESP_PLATFORM` and faked in `test/test_mock_net.cpp`.
 */

#ifndef WEB_SERVER_IDF_H
#define WEB_SERVER_IDF_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// ─── Web server ───

/**
 * @brief Start the HTTP server and register the handlers.
 * @param port TCP port to listen on.
 * @return true on success, false on error.
 */
bool web_server_idf_start(uint16_t port);

/**
 * @brief Queue a WebSocket text frame for a connected client.
 * @param fd Client socket file descriptor.
 * @param text Frame payload.
 * @param len Payload length in bytes.
 * @return true on success, false on error.
 */
bool web_server_idf_send_text(int fd, const char* text, size_t len);

#endif // WEB_SERVER_IDF_H
