/**
 * @file captive_dns_idf.h
 * @brief Host-safe adapter API for the captive-portal DNS service (design D3).
 *
 * Declared in the global namespace; implemented in `src/captive_dns_idf.cpp`
 * behind `#ifdef ESP_PLATFORM` and faked in `test/test_mock_net.cpp`.
 */

#ifndef CAPTIVE_DNS_IDF_H
#define CAPTIVE_DNS_IDF_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// ─── Captive-portal DNS ───

/**
 * @brief Start the DNS service: UDP socket on port 53 and DHCP option 114.
 * @param portal_uri URI advertised through DHCP option 114.
 * @return true on success, false on error.
 */
bool captive_dns_idf_start(const char* portal_uri);

/**
 * @brief Receive one DNS query packet without waiting.
 * @param buf       Buffer receiving the packet.
 * @param len       Size of `buf` in bytes.
 * @param peer_ip   Receives the sender's IPv4 address in host order.
 * @param peer_port Receives the sender's UDP port.
 * @return Length of the packet in bytes, or 0 when none is waiting.
 */
size_t captive_dns_idf_recv(uint8_t* buf, size_t len, uint32_t* peer_ip, uint16_t* peer_port);

/**
 * @brief Send one DNS reply packet.
 * @param buf       Packet to send.
 * @param len       Length of `buf` in bytes.
 * @param peer_ip   Destination IPv4 address in host order.
 * @param peer_port Destination UDP port.
 * @return true on success, false on error.
 */
bool captive_dns_idf_send(const uint8_t* buf, size_t len, uint32_t peer_ip, uint16_t peer_port);

#endif // CAPTIVE_DNS_IDF_H