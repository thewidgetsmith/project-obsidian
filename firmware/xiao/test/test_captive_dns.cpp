/**
 * @file test_captive_dns.cpp
 * @brief Tests for the captive-portal DNS reply builder and service
 *        (designs D2 and D4, tasks 1.1 and 1.3).
 *
 * The service tests run against the mock HAL and the network mock.
 */
#include <string.h>

#include "captive_dns.h"
#include "config.h"
#include "hal/hal.h"
#include "test_mock_hal.h"
#include "test_mock_net.h"

#include "unity.h"

using namespace obsidian;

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

void test_captive_dns_rejects_long_name() {
    // Three 63-char labels plus one 62-char label: 255 label/length bytes,
    // 256 bytes with the final zero. The name must be rejected.
    uint8_t q[12 + 255 + 1 + 4];
    uint8_t out[CONFIG_DNS_BUF_SIZE];
    q[0] = 0x12;
    q[1] = 0x34;
    q[2] = 0x01;
    q[3] = 0x00;
    q[4] = 0x00;
    q[5] = 0x01; // QDCOUNT 1
    q[6] = 0x00;
    q[7] = 0x00;
    q[8] = 0x00;
    q[9] = 0x00;
    q[10] = 0x00;
    q[11] = 0x00;
    size_t off = 12;
    for (int i = 0; i < 3; i++) {
        q[off++] = 63;
        memset(&q[off], 'a', 63);
        off += 63;
    }
    q[off++] = 62;
    memset(&q[off], 'b', 62);
    off += 62;
    q[off++] = 0x00; // end of name: total name size 256 bytes
    q[off++] = 0x00; // QTYPE A
    q[off++] = 0x01;
    q[off++] = 0x00; // QCLASS IN
    q[off++] = 0x01;
    TEST_ASSERT_EQUAL_UINT(272, off);

    TEST_ASSERT_EQUAL_UINT(0, captive_dns_build_reply(q, off, 0xC0A80401u, out, sizeof(out)));

    // A 255-byte total name (three 63-char labels plus one 61-char label)
    // still gets a reply.
    uint8_t q2[12 + 254 + 1 + 4];
    q2[0] = 0x12;
    q2[1] = 0x34;
    q2[2] = 0x01;
    q2[3] = 0x00;
    q2[4] = 0x00;
    q2[5] = 0x01; // QDCOUNT 1
    q2[6] = 0x00;
    q2[7] = 0x00;
    q2[8] = 0x00;
    q2[9] = 0x00;
    q2[10] = 0x00;
    q2[11] = 0x00;
    size_t off2 = 12;
    for (int i = 0; i < 3; i++) {
        q2[off2++] = 63;
        memset(&q2[off2], 'a', 63);
        off2 += 63;
    }
    q2[off2++] = 61;
    memset(&q2[off2], 'b', 61);
    off2 += 61;
    q2[off2++] = 0x00; // end of name: total name size 255 bytes
    q2[off2++] = 0x00; // QTYPE A
    q2[off2++] = 0x01;
    q2[off2++] = 0x00; // QCLASS IN
    q2[off2++] = 0x01;
    TEST_ASSERT_EQUAL_UINT(271, off2);

    TEST_ASSERT_EQUAL_UINT(287, captive_dns_build_reply(q2, off2, 0xC0A80401u, out, sizeof(out)));
}

// ─── Service tests (task 1.3) ───

void test_captive_dns_init_starts() {
    hal::mock::log_clear();
    TEST_ASSERT_TRUE(captive_dns_init());

    TEST_ASSERT_EQUAL_UINT(1, static_cast<int>(mock_net::dns_start_calls()));
    TEST_ASSERT_EQUAL_STRING("http://192.168.4.1/", mock_net::last_portal_uri());

    static const char expected[] = "dns: captive portal on 192.168.4.1\n";
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, hal::mock::log_data(), strlen(expected));
    TEST_ASSERT_EQUAL_UINT(static_cast<int>(strlen(expected)),
                           static_cast<int>(hal::mock::log_len()));
}

void test_captive_dns_init_fail() {
    mock_net::set_dns_start_ok(false);
    hal::mock::log_clear();

    TEST_ASSERT_FALSE(captive_dns_init());

    static const char expected[] = "dns: captive portal failed\n";
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, hal::mock::log_data(), strlen(expected));
    TEST_ASSERT_EQUAL_UINT(static_cast<int>(strlen(expected)),
                           static_cast<int>(hal::mock::log_len()));
}

void test_captive_dns_poll_replies_to_sender() {
    TEST_ASSERT_TRUE(captive_dns_init());

    uint8_t q[64];
    size_t qlen = make_query(0x1234, 0x01, "connectivitycheck.gstatic.com", 1, q);
    TEST_ASSERT_TRUE(mock_net::inject_dns_packet(q, qlen, 0xC0A80402u, 5353));

    captive_dns_poll();

    TEST_ASSERT_EQUAL_UINT(1, static_cast<int>(mock_net::dns_send_calls()));
    TEST_ASSERT_EQUAL_UINT32(0xC0A80402u, mock_net::last_dns_peer_ip());
    TEST_ASSERT_EQUAL_UINT(5353, static_cast<int>(mock_net::last_dns_peer_port()));

    uint8_t expected[63];
    size_t elen = captive_dns_build_reply(q, qlen, 0xC0A80401u, expected, sizeof(expected));
    TEST_ASSERT_EQUAL_UINT(63, static_cast<int>(elen));
    size_t sent_len = 0;
    const uint8_t* sent = mock_net::last_dns_sent(&sent_len);
    TEST_ASSERT_EQUAL_UINT(static_cast<int>(elen), static_cast<int>(sent_len));
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, sent, sent_len);
    TEST_ASSERT_EQUAL_UINT32(1u, captive_dns_reply_count());
}

void test_captive_dns_poll_drops_bad() {
    TEST_ASSERT_TRUE(captive_dns_init());

    const uint8_t bad[5] = {0x12, 0x34, 0x01, 0x00, 0x00};
    TEST_ASSERT_TRUE(mock_net::inject_dns_packet(bad, sizeof(bad), 0xC0A80402u, 5353));

    captive_dns_poll();

    TEST_ASSERT_EQUAL_UINT(0, static_cast<int>(mock_net::dns_send_calls()));
}

void test_captive_dns_poll_four_per_poll() {
    TEST_ASSERT_TRUE(captive_dns_init());

    uint8_t q[64];
    size_t qlen = make_query(0x1234, 0x01, "connectivitycheck.gstatic.com", 1, q);
    for (int i = 0; i < 6; i++) {
        TEST_ASSERT_TRUE(mock_net::inject_dns_packet(q, qlen, 0xC0A80402u, 5353));
    }

    captive_dns_poll();
    TEST_ASSERT_EQUAL_UINT(4, static_cast<int>(mock_net::dns_send_calls()));

    captive_dns_poll();
    TEST_ASSERT_EQUAL_UINT(6, static_cast<int>(mock_net::dns_send_calls()));
}

void test_captive_dns_poll_before_init_idle() {
    mock_net::set_dns_start_ok(false);
    TEST_ASSERT_FALSE(captive_dns_init());

    uint8_t q[64];
    size_t qlen = make_query(0x1234, 0x01, "connectivitycheck.gstatic.com", 1, q);
    TEST_ASSERT_TRUE(mock_net::inject_dns_packet(q, qlen, 0xC0A80402u, 5353));

    captive_dns_poll();

    TEST_ASSERT_EQUAL_UINT(0, static_cast<int>(mock_net::dns_send_calls()));
}
