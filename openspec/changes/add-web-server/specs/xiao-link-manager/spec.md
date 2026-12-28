# Spec Delta

## ADDED Requirements

### Requirement: Link state detail

`link_mgr_get_state()` SHALL report, for the main loop only: whether the link
is up; when it is down, the reason (`LINK_REASON_VERSION_MISMATCH` after a
`HELLO_ACK` with `VERSION_MISMATCH`, otherwise `LINK_REASON_NO_REPLY`), and
`LINK_REASON_NONE` while it is up; whether any uplink frame has arrived since
`link_mgr_init()`; the milliseconds since the last uplink frame (0 if none);
and the protocol version from the last `HELLO_ACK` (0 if none).

#### Scenario: No reply since boot

- **WHEN** `link_mgr_init()` and one `link_mgr_poll()` run at t = 0 with no uplink traffic
- **THEN** the state is down, `LINK_REASON_NO_REPLY`, no uplink seen, 0 ms, version 0

#### Scenario: Up

- **GIVEN** a TELEMETRY frame was polled at t = 0
- **WHEN** the state is read at t = 100
- **THEN** it is up, `LINK_REASON_NONE`, uplink seen, 100 ms

#### Scenario: Silent after the watchdog

- **GIVEN** a TELEMETRY frame was polled at t = 0
- **WHEN** `link_mgr_poll()` runs at t = 1520 with no new frame and the state is read
- **THEN** it is down, `LINK_REASON_NO_REPLY`, uplink seen, 1520 ms

#### Scenario: Version mismatch

- **WHEN** a `HELLO_ACK {version 2, VERSION_MISMATCH}` is polled
- **THEN** the state is down, `LINK_REASON_VERSION_MISMATCH`, version 2
