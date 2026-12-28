# xiao-wifi-ap Specification

## Purpose

The XIAO provides the rover's own Wi-Fi network: a WPA2 access point that the
operator's phone joins. There is no other network and no internet access.

## Requirements

### Requirement: Network name

The SSID SHALL be `CONFIG_WIFI_AP_SSID_PREFIX` (`obsidian-`) followed by the
last two bytes of the soft-AP MAC address as four uppercase hex digits, so
two rovers in one room get different names.

#### Scenario: SSID from the MAC

- **WHEN** the soft-AP MAC is `34:85:18:00:A1:B2`
- **THEN** the SSID is `obsidian-A1B2`

#### Scenario: SSID buffer too small

- **WHEN** the SSID is formatted into a buffer shorter than 14 bytes
- **THEN** formatting returns 0 and the buffer holds an empty string

### Requirement: Access point start

`wifi_mgr_init()` SHALL read the soft-AP MAC, start a WPA2 access point with
that SSID, the password `CONFIG_WIFI_AP_PASSWORD`, channel
`CONFIG_WIFI_AP_CHANNEL` (6) and at most `CONFIG_WIFI_AP_MAX_STA` (4)
stations, with Wi-Fi power save off, log `wifi: AP <ssid> channel <n>`, and
return true. If reading the MAC or starting the AP fails it SHALL log
`wifi: AP start failed` and return false. The password SHALL be checked at
compile time to be 8 to 63 characters long.

#### Scenario: AP started

- **WHEN** a host test calls `wifi_mgr_init()` with the network mock's defaults
- **THEN** it returns true, the mock saw one AP start with SSID `obsidian-A1B2`, password `0b51d1a0`, channel 6 and 4 stations, and the log contains `wifi: AP obsidian-A1B2 channel 6`

#### Scenario: AP start fails

- **WHEN** the network mock makes the AP start fail
- **THEN** `wifi_mgr_init()` returns false and the log contains `wifi: AP start failed`

#### Scenario: HIL: Phone joins

- **WHEN** the rover is powered and a phone joins `obsidian-XXXX` with the password
- **THEN** the phone gets an address in 192.168.4.x

### Requirement: Station logging

`wifi_mgr_poll()` SHALL read the number of joined stations at most every
`CONFIG_WIFI_STA_POLL_MS` (1000 ms) and log `wifi: stations <n>` each time the
number differs from the last one read (starting from 0). It SHALL NOT wait.

#### Scenario: Join and leave logged

- **GIVEN** `wifi_mgr_init()` ran at t = 0
- **WHEN** the station count becomes 1, `wifi_mgr_poll()` runs at t = 1000, the count becomes 0 and it runs at t = 2000
- **THEN** the log contains `wifi: stations 1` and then `wifi: stations 0`, once each

#### Scenario: Polled at most once a second

- **GIVEN** `wifi_mgr_init()` ran at t = 0 and the station count is 1
- **WHEN** `wifi_mgr_poll()` runs at t = 999
- **THEN** nothing is logged

#### Scenario: HIL: Stations logged

- **WHEN** a phone joins the AP and later leaves it
- **THEN** the XIAO log shows `wifi: stations 1` and then `wifi: stations 0`, and the link to the ATmega stays up
