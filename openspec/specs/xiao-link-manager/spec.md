# xiao-link-manager Specification

## Purpose

The XIAO side of the UART link: it brings the link up, sends the control state
at 100 Hz, notices when the ATmega goes quiet, and gives later features a
small API for drive commands and battery data.

## Requirements

### Requirement: Link state

The link SHALL be up while a valid uplink frame (other than a
`HELLO_ACK` with `VERSION_MISMATCH`) has arrived within the last
`CONFIG_LINK_WATCHDOG_MS` (500 ms), and down otherwise. Transitions SHALL be
logged.

#### Scenario: Up on first uplink frame

- **GIVEN** the link is down
- **WHEN** a valid TELEMETRY frame arrives
- **THEN** `link_mgr_is_up()` returns true

#### Scenario: Down after the watchdog

- **GIVEN** the link is up and the last uplink frame arrived at t
- **WHEN** `link_mgr_poll()` runs at t + 500 ms with no new frame
- **THEN** `link_mgr_is_up()` returns false

#### Scenario: HIL: Unplug and replug

- **WHEN** the UART wires are disconnected and later reconnected
- **THEN** the XIAO logs link down within about 500 ms and link up within 1 s of reconnecting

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

### Requirement: Handshake

While the link is down, the XIAO SHALL send `HELLO {PROTOCOL_VERSION}` on the
first poll and then every `CONFIG_LINK_HELLO_RETRY_MS` (1000 ms). A
`HELLO_ACK` with `VERSION_MISMATCH` SHALL keep the link down until a
`HELLO_ACK` with `OK` arrives.

#### Scenario: HELLO retries

- **GIVEN** the link is down
- **WHEN** the XIAO polls continuously for 2500 ms with no uplink traffic
- **THEN** exactly three HELLO frames were sent, at 0, 1000 and 2000 ms

#### Scenario: Version mismatch

- **WHEN** a `HELLO_ACK {version 2, VERSION_MISMATCH}` arrives, followed by TELEMETRY frames
- **THEN** the link stays down

#### Scenario: HIL: Handshake

- **WHEN** both boards are powered in either order
- **THEN** the XIAO log shows HELLO, HELLO_ACK and link up within 1 s

### Requirement: Control tick

The XIAO SHALL send `DRIVE` every `CONFIG_LINK_CONTROL_TICK_MS` (10 ms)
whether or not the link is up, carrying the current drive state with every
field clamped to −1000..1000. The state is neutral zeros until set.
`link_mgr_send_stop()` SHALL send `STOP` immediately and zero the drive state.

#### Scenario: Tick rate

- **WHEN** the XIAO polls every 1 ms for 100 ms
- **THEN** 10 DRIVE frames were sent

#### Scenario: Clamping

- **WHEN** `link_mgr_set_drive(5000, -5000, 7, 0)` is called
- **THEN** the next DRIVE frame carries 1000, −1000, 7, 0

#### Scenario: Stop

- **WHEN** `link_mgr_send_stop()` is called after a non-zero drive was set
- **THEN** a STOP frame is sent and the next DRIVE frame carries all zeros

### Requirement: Battery data

The XIAO SHALL store the latest TELEMETRY values and report them as stale
while the link is down or before any TELEMETRY has arrived.

#### Scenario: Stored telemetry

- **WHEN** TELEMETRY {11800 mV, 1500 mA, flags 0x01} arrives
- **THEN** `link_mgr_get_battery()` returns those values, not stale

#### Scenario: Stale after link loss

- **WHEN** the watchdog marks the link down
- **THEN** `link_mgr_get_battery()` reports the last values as stale

### Requirement: Telemetry log

While `TELEMETRY` frames arrive, the XIAO SHALL log one line every
`CONFIG_LINK_TELEMETRY_LOG_MS` (1000 ms) with the number of `TELEMETRY`
frames received since the previous line and the latest voltage, current and
flags, so the telemetry rate and values can be checked on the console.

#### Scenario: One line per second

- **GIVEN** the first TELEMETRY {11800 mV, −1500 mA, flags 0x03} arrived at t = 0
- **WHEN** the same frame arrives every 100 ms until t = 900 and the XIAO polls at t = 1000
- **THEN** the log contains `telemetry 10 11800 -1500 0x00000003`

### Requirement: Never blocks

`link_mgr_poll()` SHALL return without waiting on the UART and SHALL NOT
create FreeRTOS tasks or timers; all timing uses `hal::now_ms()`.

#### Scenario: Empty RX

- **WHEN** `link_mgr_poll()` runs with no bytes available
- **THEN** it returns without the mock clock advancing
