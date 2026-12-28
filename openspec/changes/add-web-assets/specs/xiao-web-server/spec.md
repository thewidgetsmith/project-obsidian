# Spec Delta

## ADDED Requirements

### Requirement: Web page and assets

The XIAO SHALL serve every file listed in
`firmware/xiao/include/web_assets.def` from the firmware: `index.html` at
`/`, every other file at `/assets/<name>`, each with its listed content type
and `Cache-Control: no-cache`. A query string SHALL be ignored when matching.
A path under `/assets/` that is not listed SHALL get a plain `404`, not the
captive-portal redirect.

#### Scenario: Lookup

- **WHEN** a host test looks up `/`, `/?x=1` and `/assets/nope.js` in the asset table
- **THEN** the first two find `index.html` with type `text/html; charset=utf-8` and the third finds nothing

#### Scenario: HIL: Assets served

- **WHEN** `curl -i http://192.168.4.1/assets/app.css` and `curl -i http://192.168.4.1/assets/nope.js` run on a laptop joined to the AP
- **THEN** the first returns `200`, `text/css; charset=utf-8` and `Cache-Control: no-cache`, and the second returns `404` with no `Location` header

## MODIFIED Requirements

### Requirement: Status JSON

The status SHALL be one JSON object with no spaces, keys in this order:
`v` (`CONFIG_WEB_API_VERSION`, 1), `link` (bool), `mv`, `ma` and `flags`
(the last battery telemetry, or `null` when none has arrived), `ctl` (bool:
whether the receiving connection holds the controller slot; always false for
`GET /status`), `err` and `err_detail` (strings), and `ssid` (the access
point's SSID, `""` when unknown).

#### Scenario: Link up

- **WHEN** the status is formatted with the link up, battery 7412 mV, 350 mA, flags 0 and no SSID
- **THEN** it is `{"v":1,"link":true,"mv":7412,"ma":350,"flags":0,"ctl":false,"err":"","err_detail":"","ssid":""}`

#### Scenario: SSID included

- **WHEN** the same status is formatted with SSID `obsidian-A1B2`
- **THEN** it ends with `"ssid":"obsidian-A1B2"}`

#### Scenario: Longest status fits

- **WHEN** the status is formatted with every field at its longest value into a `CONFIG_WEB_STATUS_BUF_SIZE` (256) byte buffer
- **THEN** formatting returns a length above 0 and below 256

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

- **WHEN** the status is formatted with the link down, no reply, uplink seen, 1520 ms silent, battery 7400 mV, -20 mA, flags 1, and no SSID
- **THEN** it is `{"v":1,"link":false,"mv":7400,"ma":-20,"flags":1,"ctl":false,"err":"link_down","err_detail":"motor controller silent for 1520 ms","ssid":""}`

#### Scenario: Never answered

- **WHEN** the status is formatted with the link down, no reply, no uplink seen, no battery and no SSID
- **THEN** it is `{"v":1,"link":false,"mv":null,"ma":null,"flags":null,"ctl":false,"err":"link_down","err_detail":"no reply from motor controller since boot","ssid":""}`

#### Scenario: Version mismatch

- **WHEN** the status is formatted with the link down, a version mismatch and peer version 2
- **THEN** `err` is `link_version` and `err_detail` is `motor controller protocol v2, XIAO v1`

## REMOVED Requirements

### Requirement: Placeholder page

**Reason**: Roadmap 005 replaces the placeholder with the real page.
**Migration**: "Web page and assets" here serves the page; its behavior is
specified in `xiao-web-ui`.
