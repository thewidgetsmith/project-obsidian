/**
 * @file captive_dns.h
 * @brief Captive-portal DNS reply builder and service (designs D2, D4).
 *
 * Free functions in the global namespace, prefixed by module.
 */
#ifndef CAPTIVE_DNS_H
#define CAPTIVE_DNS_H

#include <stddef.h>
#include <stdint.h>

// ─── Reply builder ───

/**
 * @brief Build a DNS reply for a captive-portal A query.
 *
 * @param query   Received DNS query packet.
 * @param qlen    Length of `query` in bytes.
 * @param ip      IPv4 address in host order (0xC0A80401 is 192.168.4.1).
 * @param out     Buffer for the reply.
 * @param out_len Size of `out` in bytes.
 * @return Length of the reply in bytes, or 0 for no reply.
 */
size_t captive_dns_build_reply(const uint8_t* query, size_t qlen, uint32_t ip, uint8_t* out,
                               size_t out_len);

// ─── Service ───

/**
 * @brief Start the captive-portal DNS service.
 * @return true on success, false on error.
 */
bool captive_dns_init();

/**
 * @brief Answer waiting DNS queries, at most CONFIG_DNS_MAX_PER_POLL per call.
 */
void captive_dns_poll();

/**
 * @brief Number of replies sent since init.
 * @return Reply count.
 */
uint32_t captive_dns_reply_count();

#endif // CAPTIVE_DNS_H
