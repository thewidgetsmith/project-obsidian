# xiao-web-server Specification

## Purpose

The XIAO serves the phone over HTTP on the rover's access point: a page at `/`
and the rover's status as JSON, including a stable code and a technical
detail when something inside the rover is wrong.

## Requirements

### Requirement: HTTP server start

`web_server_init()` SHALL start the HTTP server on port `CONFIG_WEB_HTTP_PORT`
(80), log `web: http server on port 80` and return true; if the server does
not start it SHALL log `web: http server failed` and return false.
`app_init()` SHALL call it after `link_mgr` and log `web_server: OK` or
`web_server: FAIL`. `app_loop_once()` SHALL call `wifi_mgr_poll()`,
`web_server_poll()` and then `link_mgr_poll()`.

#### Scenario: Server started

- **WHEN** a host test calls `web_server_init()` with the network mock's defaults
- **THEN** it returns true, the mock saw one start on port 80, and the log is `web: http server on port 80`

#### Scenario: Server fails to start

- **WHEN** the network mock makes the server start fail
- **THEN** `web_server_init()` returns false and the log is `web: http server failed`

#### Scenario: Boot log

- **WHEN** a host test calls `app_init()` with the mocks' defaults
- **THEN** the log is `XIAO firmware starting`, `wifi: AP obsidian-A1B2 channel 6`, `wifi_mgr: OK`, `link_mgr: OK`, `web: http server on port 80`, `web_server: OK`, then the summary line

### Requirement: Placeholder page

`GET /` SHALL return the HTML file `firmware/xiao/web/index.html`, embedded in
the firmware, as `text/html`. The page SHALL show its title and the live
`/status` JSON, refreshed every second, until roadmap 005 replaces it.

#### Scenario: HIL: Page loads

- **WHEN** a browser on a phone joined to the AP opens `http://192.168.4.1/`
- **THEN** it shows "Obsidian rover" and a status JSON that refreshes every second

### Requirement: Status JSON

The status SHALL be one JSON object with no spaces, keys in this order:
`v` (`CONFIG_WEB_API_VERSION`, 1), `link` (bool), `mv`, `ma` and `flags`
(the last battery telemetry, or `null` when none has arrived), `ctl` (bool:
whether the receiving connection holds the controller slot; always false for
`GET /status`), `err` and `err_detail` (strings).

#### Scenario: Link up

- **WHEN** the status is formatted with the link up and battery 7412 mV, 350 mA, flags 0
- **THEN** it is `{"v":1,"link":true,"mv":7412,"ma":350,"flags":0,"ctl":false,"err":"","err_detail":""}`

#### Scenario: Buffer too small

- **WHEN** the status is formatted into a 16-byte buffer
- **THEN** formatting returns 0 and the buffer holds an empty string

### Requirement: Status error codes

`err` SHALL be a stable code: `""` while the link is up, `link_down` when the
motor controller does not answer, `link_version` on a protocol version
mismatch; later changes may add codes. `err_detail` SHALL be a technical
sentence for troubleshooting: `""` while the link is up,
`motor controller silent for <n> ms` or
`no reply from motor controller since boot` for `link_down`, and
`motor controller protocol v<peer>, XIAO v<own>` for `link_version`.

#### Scenario: Silent motor controller

- **WHEN** the status is formatted with the link down, no reply, uplink seen, 1520 ms silent, and battery 7400 mV, -20 mA, flags 1
- **THEN** it is `{"v":1,"link":false,"mv":7400,"ma":-20,"flags":1,"ctl":false,"err":"link_down","err_detail":"motor controller silent for 1520 ms"}`

#### Scenario: Never answered

- **WHEN** the status is formatted with the link down, no reply, no uplink seen and no battery
- **THEN** it is `{"v":1,"link":false,"mv":null,"ma":null,"flags":null,"ctl":false,"err":"link_down","err_detail":"no reply from motor controller since boot"}`

#### Scenario: Version mismatch

- **WHEN** the status is formatted with the link down, a version mismatch and peer version 2
- **THEN** `err` is `link_version` and `err_detail` is `motor controller protocol v2, XIAO v1`

### Requirement: Status endpoint

`GET /status` SHALL return the status JSON as `application/json` with
`Cache-Control: no-store`. The JSON SHALL be built from a snapshot that
`web_server_poll()` publishes from the main loop at most every
`CONFIG_WEB_SNAPSHOT_MS` (100 ms), and once in `web_server_init()`; it is
copied in and out under the HAL critical section, never by calling
`link_mgr` from the server's task.

#### Scenario: Snapshot refresh

- **GIVEN** `link_mgr_init()` and `web_server_init()` ran at t = 0 and a TELEMETRY frame was then polled by `link_mgr_poll()` at t = 0
- **WHEN** `web_server_poll()` runs at t = 99 and then at t = 100
- **THEN** the status shows `"link":false` after the first and `"link":true` with the battery values after the second

#### Scenario: Read under the critical section

- **WHEN** a host test formats the status with `web_server_status_json()`
- **THEN** the mock's critical-section entry count went up by one and its depth is 0 afterwards

#### Scenario: HIL: curl

- **WHEN** `curl -i http://192.168.4.1/status` runs on a laptop joined to the AP, first with the link up and then with the UART wires unplugged
- **THEN** it returns `200`, `application/json` and `"link":true` with battery values, then `"err":"link_down"` with a `silent for … ms` detail that grows between calls
