# Spec Delta

## ADDED Requirements

### Requirement: Network name readable

`wifi_mgr_ssid()` SHALL return the SSID set by the last successful
`wifi_mgr_init()`, and an empty string before it or when the last
`wifi_mgr_init()` failed.

#### Scenario: After start

- **WHEN** a host test calls `wifi_mgr_init()` with the network mock's defaults
- **THEN** `wifi_mgr_ssid()` returns `obsidian-A1B2`

#### Scenario: After a failed start

- **GIVEN** `wifi_mgr_init()` succeeded once
- **WHEN** the network mock makes reading the MAC fail and `wifi_mgr_init()` runs again
- **THEN** `wifi_mgr_ssid()` returns an empty string
