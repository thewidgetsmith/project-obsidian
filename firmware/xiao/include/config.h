/**
 * @file config.h
 * @brief Compile-time configuration for the XIAO ESP32-S3 firmware.
 *
 * Tunables and pin assignments. Pin numbers mirror the "Firmware
 * Assignments" table in docs/hardware/xiao-esp32s3-sense.md, the single
 * source of truth for GPIO use. Change the hardware page first, then here.
 */

#ifndef CONFIG_H
#define CONFIG_H

// ─── UART link ───
#define CONFIG_UART_PORT 1           ///< UART peripheral number (UART_NUM_1)
#define CONFIG_UART_BAUD 115200      ///< Link baud rate
#define CONFIG_UART_RX_BUF_SIZE 1024 ///< RX ring buffer size (bytes)
#define CONFIG_UART_TX_BUF_SIZE 1024 ///< TX ring buffer size (bytes)

// ─── Application loop ───
#define CONFIG_LOOP_PERIOD_MS 10 ///< Main loop period in milliseconds

// ─── Link manager ───
#define CONFIG_LINK_CONTROL_TICK_MS 10    ///< Minimum period between DRIVE ticks
#define CONFIG_LINK_HELLO_RETRY_MS 1000   ///< Minimum period between HELLO retries while down
#define CONFIG_LINK_WATCHDOG_MS 500       ///< Time without uplink activity before the link is down
#define CONFIG_LINK_TELEMETRY_LOG_MS 1000 ///< Minimum period between telemetry log lines

// ─── Wi-Fi access point ───
#define CONFIG_WIFI_AP_SSID_PREFIX "obsidian-" ///< SSID prefix; 4 MAC hex digits follow
#define CONFIG_WIFI_AP_PASSWORD                                                                    \
    "0b51d1a0"                       ///< WPA2 password (committed on purpose: toy, no internet)
#define CONFIG_WIFI_AP_CHANNEL 6     ///< 2.4 GHz channel
#define CONFIG_WIFI_AP_MAX_STA 4     ///< Maximum joined stations
#define CONFIG_WIFI_STA_POLL_MS 1000 ///< Station-count poll period

// ─── Pin assignments ───
#define CONFIG_UART_TX_PIN 43 ///< Link TX → ATmega D0
#define CONFIG_UART_RX_PIN 44 ///< Link RX ← ATmega D1

#define CONFIG_CAMERA_PWDN_PIN (-1)  ///< Camera power down (not connected)
#define CONFIG_CAMERA_RESET_PIN (-1) ///< Camera reset (not connected)
#define CONFIG_CAMERA_XCLK_PIN 10    ///< Camera XCLK
#define CONFIG_CAMERA_SIOD_PIN 40    ///< Camera I2C data
#define CONFIG_CAMERA_SIOC_PIN 39    ///< Camera I2C clock
#define CONFIG_CAMERA_VSYNC_PIN 38   ///< Camera VSYNC
#define CONFIG_CAMERA_HREF_PIN 47    ///< Camera HREF
#define CONFIG_CAMERA_PCLK_PIN 13    ///< Camera pixel clock
#define CONFIG_CAMERA_D0_PIN 15      ///< Camera data 0
#define CONFIG_CAMERA_D1_PIN 17      ///< Camera data 1
#define CONFIG_CAMERA_D2_PIN 18      ///< Camera data 2
#define CONFIG_CAMERA_D3_PIN 16      ///< Camera data 3
#define CONFIG_CAMERA_D4_PIN 14      ///< Camera data 4
#define CONFIG_CAMERA_D5_PIN 12      ///< Camera data 5
#define CONFIG_CAMERA_D6_PIN 11      ///< Camera data 6
#define CONFIG_CAMERA_D7_PIN 48      ///< Camera data 7

#define CONFIG_SD_CS_PIN 21  ///< microSD chip select
#define CONFIG_SD_SCLK_PIN 7 ///< microSD SPI clock
#define CONFIG_SD_MISO_PIN 8 ///< microSD SPI MISO
#define CONFIG_SD_MOSI_PIN 9 ///< microSD SPI MOSI

#define CONFIG_I2S_MIC_CLK_PIN 42  ///< PDM microphone clock
#define CONFIG_I2S_MIC_DATA_PIN 41 ///< PDM microphone data

#define CONFIG_I2S_SPK_BCLK_PIN 1  ///< Speaker bit clock (provisional)
#define CONFIG_I2S_SPK_LRCLK_PIN 2 ///< Speaker left/right clock (provisional)
#define CONFIG_I2S_SPK_DATA_PIN 4  ///< Speaker data (provisional)

#define CONFIG_I2C_SDA_PIN 5 ///< I2C data
#define CONFIG_I2C_SCL_PIN 6 ///< I2C clock

#define CONFIG_LED_PIN 21 ///< User LED (only while SD is unmounted)

// ─── Web server ───
#define CONFIG_WEB_API_VERSION 1       ///< "v" in the status JSON
#define CONFIG_WEB_STATUS_BUF_SIZE 192 ///< Bytes for one status JSON
#define CONFIG_WEB_HTTP_PORT 80        ///< HTTP server port
#define CONFIG_WEB_SNAPSHOT_MS 100     ///< Status snapshot refresh period

// ─── Web control ───
#define CONFIG_WEB_CMD_MAX_LEN 64 ///< Longest command frame (bytes)
#define CONFIG_WEB_CMD_VERB_MAX 8 ///< Longest verb (letters)
#define CONFIG_WEB_CMD_MAX_ARGS 4 ///< Most arguments any verb takes
#define CONFIG_WEB_WS_RX_MAX 128  ///< Largest WebSocket frame read; larger closes the socket
#define CONFIG_WEB_CONTROL_TIMEOUT_MS 300 ///< No valid command this long -> STOP
#define CONFIG_WEB_STATUS_PUSH_MS 500     ///< Status push period to the controller
#define CONFIG_WEB_WS_CLOSE_BUSY 4001     ///< Close code for a refused client

// ─── Captive portal ───
#define CONFIG_WIFI_AP_IP_U32 0xC0A80401u   ///< 192.168.4.1, ESP-IDF's default soft-AP address
#define CONFIG_WIFI_AP_IP_STR "192.168.4.1" ///< The same address as text
#define CONFIG_CAPTIVE_PORTAL_URI "http://192.168.4.1/" ///< DHCP option 114 and redirect target
#define CONFIG_DNS_PORT 53                              ///< DNS UDP port
#define CONFIG_DNS_BUF_SIZE 512                         ///< Largest DNS packet handled
#define CONFIG_DNS_MAX_PER_POLL 4                       ///< Packets answered per poll
#define CONFIG_DNS_TTL_S 60                             ///< TTL of the A answer (seconds)

#endif // CONFIG_H