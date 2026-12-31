/**
 * @file test_captive_dns.cpp
 * @brief Tests for the captive-portal DNS reply builder (design D2, task 1.1).
 */
#include <string.h>

#include "captive_dns.h"
#include "config.h"

#include "unity.h"

// ─── Helpers ───

/**
 * @brief Build a DNS query packet.
 *
 * Writes a 12-byte header (ID, `flags_hi` then 0x00, QDCOUNT 1, other
 * counts 0), the name as labels split on `.` ending with 0, QTYPE and
 * QCLASS 1.
 *
 * @param id        DNS message ID.
 * @param flags_hi  High byte of the flags (bit 0 is RD).
 * @param name      Dotted name, e.g. "connectivitycheck.gstatic.com".
 * @param qtype     Question type (1 = A).
 * @param out       Buffer for the query.
 * @return Length of the query in bytes.
 */
static size_t make_query(uint16_t id, uint8_t flags_hi, const char* name, uint16_t qtype,
                         uint8_t* out) {
    out[0] = (uint8_t)(id >> 8);
    out[1] = (uint8_t)(id);
    out[2] = flags_hi;
    out[3] = 0x00;
    out[4] = 0x00;
    out[5] = 0x01; // QDCOUNT 1
    out[6] = 0x00;
    out[7] = 0x00;
    out[8] = 0x00;
    out[9] = 0x00;
    out[10] = 0x00;
    out[11] = 0x00;
    size_t off = 12;
    const char* p = name;
    while (*p != '\0') {
        const char* dot = strchr(p, '.');
        size_t len = (dot != nullptr) ? (size_t)(dot - p) : strlen(p);
        TEST_ASSERT_LESS_THAN(64, len);
        out[off++] = (uint8_t)len;
        memcpy(&out[off], p, len);
        off += len;
        if (dot == nullptr) {
            break;
        }
        p = dot + 1;
    }
    out[off++] = 0x00; // end of name
    out[off++] = (uint8_t)(qtype >> 8);
    out[off++] = (uint8_t)(qtype);
    out[off++] = 0x00; // QCLASS 1 (IN)
    out[off++] = 0x01;
    return off;
}

// ─── Tests ───

void test_captive_dns_a_query_answered() {
    uint8_t q[64];
    uint8_t out[CONFIG_DNS_BUF_SIZE];
    size_t qlen = make_query(0x1234, 0x01, "connectivitycheck.gstatic.com", 1, q);
    TEST_ASSERT_EQUAL_UINT(47, qlen);

    size_t n = captive_dns_build_reply(q, qlen, 0xC0A80401u, out, sizeof(out));
    TEST_ASSERT_EQUAL_UINT(63, n);

    static const uint8_t header[] = {0x12, 0x34, 0x85, 0x00, 0x00, 0x01,
                                     0x00, 0x01, 0x00, 0x00, 0x00, 0x00};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(header, out, 12);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(&q[12], &out[12], 35); // question, bytes 12-46
    static const uint8_t answer[] = {0xC0, 0x0C, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00,
                                     0x00, 0x3C, 0x00, 0x04, 0xC0, 0xA8, 0x04, 0x01};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(answer, &out[47], 16);
}

void test_captive_dns_rd_copied() {
    uint8_t q[64];
    uint8_t out[CONFIG_DNS_BUF_SIZE];
    size_t qlen = make_query(0x1234, 0x00, "connectivitycheck.gstatic.com", 1, q);

    size_t n = captive_dns_build_reply(q, qlen, 0xC0A80401u, out, sizeof(out));
    TEST_ASSERT_EQUAL_UINT(63, n);
    TEST_ASSERT_EQUAL_UINT8(0x84, out[2]);
}

void test_captive_dns_aaaa_no_answer() {
    uint8_t q[64];
    uint8_t out[CONFIG_DNS_BUF_SIZE];
    size_t qlen = make_query(0x1234, 0x01, "connectivitycheck.gstatic.com", 28, q);

    size_t n = captive_dns_build_reply(q, qlen, 0xC0A80401u, out, sizeof(out));
    TEST_ASSERT_EQUAL_UINT(qlen, n);
    TEST_ASSERT_EQUAL_UINT8(0x00, out[6]);
    TEST_ASSERT_EQUAL_UINT8(0x00, out[7]);
}

void test_captive_dns_edns_dropped() {
    uint8_t q[80];
    uint8_t out[CONFIG_DNS_BUF_SIZE];
    size_t qlen = make_query(0x1234, 0x01, "connectivitycheck.gstatic.com", 1, q);
    q[10] = 0x00;
    q[11] = 0x01; // ARCOUNT 1
    static const uint8_t opt[] = {0x00, 0x00, 0x29, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    memcpy(&q[qlen], opt, sizeof(opt));
    qlen += sizeof(opt);

    size_t n = captive_dns_build_reply(q, qlen, 0xC0A80401u, out, sizeof(out));
    TEST_ASSERT_EQUAL_UINT(qlen - 11 + 16, n);
    TEST_ASSERT_EQUAL_UINT8(0x00, out[10]);
    TEST_ASSERT_EQUAL_UINT8(0x00, out[11]);
}

void test_captive_dns_rejects_short() {
    uint8_t q[11] = {0};
    uint8_t out[CONFIG_DNS_BUF_SIZE];
    TEST_ASSERT_EQUAL_UINT(0, captive_dns_build_reply(q, 11, 0xC0A80401u, out, sizeof(out)));
}

void test_captive_dns_rejects_response() {
    uint8_t q[64];
    uint8_t out[CONFIG_DNS_BUF_SIZE];
    size_t qlen = make_query(0x1234, 0x81, "connectivitycheck.gstatic.com", 1, q);
    TEST_ASSERT_EQUAL_UINT(0, captive_dns_build_reply(q, qlen, 0xC0A80401u, out, sizeof(out)));
}

void test_captive_dns_rejects_two_questions() {
    uint8_t q[64];
    uint8_t out[CONFIG_DNS_BUF_SIZE];
    size_t qlen = make_query(0x1234, 0x01, "connectivitycheck.gstatic.com", 1, q);
    q[5] = 0x02; // QDCOUNT 2
    TEST_ASSERT_EQUAL_UINT(0, captive_dns_build_reply(q, qlen, 0xC0A80401u, out, sizeof(out)));
}

void test_captive_dns_rejects_pointer() {
    uint8_t q[64];
    uint8_t out[CONFIG_DNS_BUF_SIZE];
    size_t qlen = make_query(0x1234, 0x01, "connectivitycheck.gstatic.com", 1, q);
    q[12] = 0xC0; // compression pointer
    q[13] = 0x0C;
    TEST_ASSERT_EQUAL_UINT(0, captive_dns_build_reply(q, qlen, 0xC0A80401u, out, sizeof(out)));
}

void test_captive_dns_rejects_truncated() {
    uint8_t q[64];
    uint8_t out[CONFIG_DNS_BUF_SIZE];
    size_t qlen = make_query(0x1234, 0x01, "connectivitycheck.gstatic.com", 1, q);
    TEST_ASSERT_EQUAL_UINT(0, captive_dns_build_reply(q, qlen - 2, 0xC0A80401u, out, sizeof(out)));
}

void test_captive_dns_out_buffer_small() {
    uint8_t q[64];
    uint8_t out[62];
    size_t qlen = make_query(0x1234, 0x01, "connectivitycheck.gstatic.com", 1, q);
    TEST_ASSERT_EQUAL_UINT(0, captive_dns_build_reply(q, qlen, 0xC0A80401u, out, sizeof(out)));
}
