/**
 * @file test_net_mock.cpp
 * @brief Tests for the network mock (design D7).
 *
 * The mock's own tests live here because `tools/check-conventions.py`
 * does not look for test definitions in `test_mock_*.cpp` files.
 */

#include <unity.h>

#include "test_mock_net.h"
#include <captive_dns_idf.h>
#include <config.h>
#include <web_server_idf.h>
#include <wifi_mgr_idf.h>

void test_net_mock_defaults() {
    // Default MAC: 34:85:18:00:A1:B2
    uint8_t mac[6];
    TEST_ASSERT_TRUE(wifi_mgr_idf_read_mac(mac));
    TEST_ASSERT_EQUAL_UINT8(0x34, mac[0]);
    TEST_ASSERT_EQUAL_UINT8(0x85, mac[1]);
    TEST_ASSERT_EQUAL_UINT8(0x18, mac[2]);
    TEST_ASSERT_EQUAL_UINT8(0x00, mac[3]);
    TEST_ASSERT_EQUAL_UINT8(0xA1, mac[4]);
    TEST_ASSERT_EQUAL_UINT8(0xB2, mac[5]);

    // start_ap succeeds by default
    TEST_ASSERT_TRUE(wifi_mgr_idf_start_ap("a", "b", 1, 2));
    TEST_ASSERT_EQUAL_UINT16(1, mock_net::start_ap_calls());

    // station count defaults to 0
    TEST_ASSERT_EQUAL_INT(0, wifi_mgr_idf_station_count());
}

void test_net_mock_web_defaults() {
    // web_server_idf_start succeeds by default and records the port
    TEST_ASSERT_TRUE(web_server_idf_start(8080));
    TEST_ASSERT_EQUAL_UINT16(1, mock_net::web_start_calls());
    TEST_ASSERT_EQUAL_UINT16(8080, mock_net::last_web_port());
}

void test_net_mock_ws_defaults() {
    // web_server_idf_send_text succeeds by default and records fd and text
    TEST_ASSERT_TRUE(web_server_idf_send_text(3, "hi", 2));
    TEST_ASSERT_EQUAL_UINT16(1, mock_net::ws_send_calls());
    TEST_ASSERT_EQUAL_INT(3, mock_net::last_ws_fd());
    TEST_ASSERT_EQUAL_STRING("hi", mock_net::last_ws_text());
}

void test_net_mock_dns_defaults() {
    // captive_dns_idf_start succeeds by default and records the portal URI
    TEST_ASSERT_TRUE(captive_dns_idf_start("u"));
    TEST_ASSERT_EQUAL_STRING("u", mock_net::last_portal_uri());

    // recv returns 0 when nothing is injected
    uint8_t buf[CONFIG_DNS_BUF_SIZE];
    uint32_t peer_ip = 0;
    uint16_t peer_port = 0;
    TEST_ASSERT_EQUAL_UINT(0, captive_dns_idf_recv(buf, sizeof(buf), &peer_ip, &peer_port));

    // an injected packet comes back with its peer
    const uint8_t pkt[3] = {0x01, 0x02, 0x03};
    TEST_ASSERT_TRUE(mock_net::inject_dns_packet(pkt, 3, 0xC0A80402u, 5353));
    TEST_ASSERT_EQUAL_UINT(3, captive_dns_idf_recv(buf, sizeof(buf), &peer_ip, &peer_port));
    TEST_ASSERT_EQUAL_UINT8_ARRAY(pkt, buf, 3);
    TEST_ASSERT_EQUAL_UINT32(0xC0A80402u, peer_ip);
    TEST_ASSERT_EQUAL_UINT16(5353, peer_port);

    // send records the call count and the peer
    TEST_ASSERT_TRUE(captive_dns_idf_send(pkt, 3, 0xC0A80402u, 5353));
    TEST_ASSERT_EQUAL_UINT16(1, mock_net::dns_send_calls());
    TEST_ASSERT_EQUAL_UINT32(0xC0A80402u, mock_net::last_dns_peer_ip());
    TEST_ASSERT_EQUAL_UINT16(5353, mock_net::last_dns_peer_port());
}
