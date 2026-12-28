# Spec Delta

## Purpose

The rover answers to `obsidian.local` on its own access point, and announces
its web page as an HTTP service, so users can reach it by name.

## ADDED Requirements

### Requirement: mDNS name and service

`mdns_svc_init()` SHALL start mDNS with host name `CONFIG_MDNS_HOSTNAME`
(`obsidian`), instance name `CONFIG_MDNS_INSTANCE` (`Obsidian rover`) and an
`_http._tcp` service on `CONFIG_WEB_HTTP_PORT` (80), log `mdns: obsidian.local`
and return true; if mDNS does not start it SHALL log `mdns: start failed` and
return false.

#### Scenario: Started

- **WHEN** a host test calls `mdns_svc_init()` with the network mock's defaults
- **THEN** it returns true, the mock saw one start with `obsidian`, `Obsidian rover` and port 80, and the log is `mdns: obsidian.local`

#### Scenario: Start fails

- **WHEN** the network mock makes the mDNS start fail
- **THEN** `mdns_svc_init()` returns false and the log is `mdns: start failed`

#### Scenario: HIL: Name resolves

- **WHEN** a browser on a phone or laptop joined to the AP opens `http://obsidian.local/`
- **THEN** it shows the placeholder page

#### Scenario: HIL: Service listed

- **WHEN** `dns-sd -B _http._tcp` or `avahi-browse -rt _http._tcp` runs on a laptop joined to the AP
- **THEN** it lists `Obsidian rover` on port 80

### Requirement: mDNS at boot

`app_init()` SHALL call `mdns_svc_init()` after `captive_dns` and log
`mdns_svc: OK` or `mdns_svc: FAIL`. mDNS needs no polling.

#### Scenario: Boot log

- **WHEN** a host test calls `app_init()` with the mocks' defaults
- **THEN** the log ends with `captive_dns: OK`, `mdns: obsidian.local`, `mdns_svc: OK` and the summary line
