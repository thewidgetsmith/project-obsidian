# Spec Delta

## ADDED Requirements

### Requirement: Connection

The page SHALL open a WebSocket to `/ws` on load and show its state in the
header: `Connecting…`, `Connected`, `Reconnecting…` or `Watching`. When the
socket closes with any code but 4001 the page SHALL reconnect after 500,
1000, 2000 ms and then every 4000 ms, starting again at 500 ms after a
successful open. Each status text frame SHALL update the status panel.

#### Scenario: Reconnect backoff

- **GIVEN** the socket closes with code 1006 five times in a row, the page reconnecting each time
- **WHEN** the reconnect delays are recorded
- **THEN** they are 500, 1000, 2000, 4000 and 4000 ms, and after an open the next one is 500 ms

#### Scenario: Status frames

- **WHEN** the socket receives the text `{"v":1}` and then `{`
- **THEN** the first updates the panel and the second is ignored

#### Scenario: HIL: Rover reboot

- **WHEN** the XIAO is reset while the page is open
- **THEN** the header shows `Reconnecting…` and then `Connected` again without reloading the page

### Requirement: Status panel

The status panel SHALL show the link as `Up` or `Down`; the battery as
volts and amps with two decimals, or `—` without telemetry; the controller
as `You` or `Not you`; and one badge for each set telemetry flag
(`Motors enabled`, plus the faults `Link timeout`, `Overvoltage`,
`Undervoltage` and `Overcurrent` in a warning color). The flag bits SHALL
match `PROTOCOL_FLAG_*` in `firmware/shared/protocol.h`.

#### Scenario: Values

- **WHEN** the status has link true, 7412 mV, 350 mA and flags 0x1E
- **THEN** the panel shows `Up`, `7.41 V`, `0.35 A` and the four fault badges

#### Scenario: Flags match the protocol

- **WHEN** a host test reads every `PROTOCOL_FLAG_*` from `firmware/shared/protocol.h`
- **THEN** each has a badge with the same bit, and each badge has a flag

#### Scenario: HIL: Live battery

- **WHEN** the page is open with the ATmega running on battery
- **THEN** the voltage and current match the ATmega's telemetry and update at least once a second

### Requirement: Stale status

When no status has arrived for 1500 ms, or none since the page loaded, the
panel SHALL dim its values and show `Status stale`, without closing the
socket.

#### Scenario: Stale after 1500 ms

- **WHEN** the last status arrived at t = 1000 ms
- **THEN** the status is fresh at t = 2499 and stale at t = 2500, and it is stale before any status

### Requirement: Error messages

A non-empty `err` SHALL show a banner whose text comes from a table of
codes: `link_down` → `The rover's drive controller isn't responding. Check its power and wiring.`;
`link_version` → `The rover's drive controller has different firmware. Update both boards.`;
any other code → `The rover reported an internal error.` Each time `err`
changes to a non-empty code the page SHALL call
`console.error("[obsidian]", err, err_detail)` once.

#### Scenario: Known and unknown codes

- **WHEN** the message is looked up for `link_down`, `motor_fault` and an empty code
- **THEN** it is the drive controller message, the internal error message and no message

#### Scenario: Logged once per change

- **WHEN** the status reports `link_down` twice, then `link_version`, then no error, then `link_down`
- **THEN** the console gets three `[obsidian]` lines: `link_down`, `link_version`, `link_down`

#### Scenario: HIL: Unplugged motor controller

- **WHEN** the UART wires are unplugged while the page is open on a laptop
- **THEN** the banner shows the drive controller message and the console shows one `[obsidian] link_down motor controller silent for … ms` line

### Requirement: API version check

When the status `v` is not 1 the page SHALL show
`Page and firmware don't match. Reload the page; if this stays, update the rover's firmware.`
and log `[obsidian] api_version status v<n>, page v1` once.

#### Scenario: Version mismatch

- **WHEN** a status with `v` 2 is shown
- **THEN** the view reports the version as not matching

### Requirement: Controller busy

When the socket closes with code 4001 the page SHALL stop reconnecting,
show `Another device is driving the rover.` with a `Take over when free`
button, and fetch `GET /status` every 1000 ms to keep the panel live. The
button SHALL stop polling and open the socket again; it SHALL NOT affect the
device that is driving.

#### Scenario: Busy polling

- **WHEN** the socket closes with code 4001
- **THEN** the state is busy, no reconnect is scheduled, `/status` is fetched with `cache: 'no-store'` and fetched again 1000 ms later, also after a failed fetch

#### Scenario: Take over

- **WHEN** Take over when free is used while busy, and again while connected
- **THEN** the first stops polling and opens a new socket, and the second does nothing

#### Scenario: HIL: Second phone

- **WHEN** a second phone opens the page while the first is connected, and then the first closes its page and the second taps Take over when free
- **THEN** the second shows the busy banner with a live status, then `Connected` with controller `You`
