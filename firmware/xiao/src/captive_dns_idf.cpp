/**
 * @file captive_dns_idf.cpp
 * @brief ESP-IDF adapter for the captive-portal DNS service (design D5).
 *
 * Thin calls into ESP-IDF only; the service (`src/captive_dns.cpp`) logs and
 * decides. The whole body is inside `#ifdef ESP_PLATFORM`; host tests link
 * the fake in `test/test_mock_net.cpp` instead.
 */

#include "captive_dns_idf.h"

#include "config.h"

#include <cstring>

#ifdef ESP_PLATFORM
#include <fcntl.h>

#include "esp_netif.h"
#include "lwip/sockets.h"

// ─── DNS service ───

static int s_sock = -1;

bool captive_dns_idf_start(const char* portal_uri) {
    esp_netif_t* ap = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
    if (ap == nullptr) {
        return false;
    }
    esp_netif_dhcps_stop(ap);
    if (esp_netif_dhcps_option(ap, ESP_NETIF_OP_SET, ESP_NETIF_CAPTIVEPORTAL_URI, (void*)portal_uri,
                               strlen(portal_uri)) != ESP_OK) {
        esp_netif_dhcps_start(ap); // leave the AP with DHCP even if the option failed
        return false;
    }
    esp_netif_dhcps_start(ap);

    s_sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s_sock < 0) {
        return false;
    }
    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(CONFIG_DNS_PORT);
    if (bind(s_sock, (sockaddr*)&addr, sizeof(addr)) != 0 ||
        fcntl(s_sock, F_SETFL, O_NONBLOCK) != 0) {
        close(s_sock);
        s_sock = -1;
        return false;
    }
    return true;
}

size_t captive_dns_idf_recv(uint8_t* buf, size_t len, uint32_t* peer_ip, uint16_t* peer_port) {
    if (s_sock < 0) {
        return 0;
    }
    sockaddr_in peer = {};
    socklen_t peer_len = sizeof(peer);
    ssize_t received = recvfrom(s_sock, buf, len, MSG_DONTWAIT, (sockaddr*)&peer, &peer_len);
    if (received <= 0) {
        return 0;
    }
    if (peer_ip != nullptr) {
        *peer_ip = ntohl(peer.sin_addr.s_addr);
    }
    if (peer_port != nullptr) {
        *peer_port = ntohs(peer.sin_port);
    }
    return (size_t)received;
}

bool captive_dns_idf_send(const uint8_t* buf, size_t len, uint32_t peer_ip, uint16_t peer_port) {
    if (s_sock < 0) {
        return false;
    }
    sockaddr_in peer = {};
    peer.sin_family = AF_INET;
    peer.sin_addr.s_addr = htonl(peer_ip);
    peer.sin_port = htons(peer_port);
    ssize_t sent = sendto(s_sock, buf, len, 0, (sockaddr*)&peer, sizeof(peer));
    return sent == (ssize_t)len;
}

#endif // ESP_PLATFORM
