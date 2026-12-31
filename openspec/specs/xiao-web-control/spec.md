# xiao-web-control Specification

## Purpose

The phone drives the rover over a WebSocket on the XIAO's HTTP server: one
text command per frame, one controlling phone at a time, and a stop the rover
makes by itself when control is lost.

## Requirements

### Requirement: Command grammar

A command SHALL be one WebSocket text frame of at most `CONFIG_WEB_CMD_MAX_LEN`
(64) bytes: a verb of 1 to 8 uppercase letters, then the verb's arguments,
separated by one or more spaces. Arguments SHALL be decimal integers with an
optional leading `-` and at most 6 digits. Leading spaces and trailing spaces,
`\r` and `\n` SHALL be ignored. Any other character, a wrong argument count, or
an argument outside the verb's range SHALL make the command bad.

#### Scenario: Drive command

- **WHEN** `D 500 0 -200 0` is parsed
- **THEN** it is the drive command with arguments 500, 0, −200, 0

#### Scenario: Extra spaces and newline

- **WHEN** `  D  1  2  3  4 \n` is parsed
- **THEN** it is the drive command with arguments 1, 2, 3, 4

#### Scenario: Bad commands

- **WHEN** `D 500 0 -200`, `D 1001 0 0 0`, `D 5 x 0 0`, `D +5 0 0 0`, `d 1 2 3 4`, `S 1`, `D 1 2 3 4\t`, an empty frame or a 65-byte frame is parsed
- **THEN** each one is bad

### Requirement: Extensible command table

Verbs SHALL be defined by one table of `{verb, argument count, minimum,
maximum}` rows, indexed by a command id, with `D` (4 arguments, ±1000) and
`S` (no arguments). A well-formed command whose verb is not in the table
SHALL be unknown: ignored and counted, never treated as bad, so an older
rover tolerates a newer page.

#### Scenario: Table rows

- **WHEN** the table is read
- **THEN** the drive row is `D`, 4 arguments, −1000 to 1000, and the stop row is `S`, 0 arguments

#### Scenario: Unknown verb

- **WHEN** `L 1` is parsed
- **THEN** it is unknown, not bad

### Requirement: Controller slot

The first WebSocket to open `/ws` while no controller is connected SHALL hold
the controller slot. Any other WebSocket that opens meanwhile SHALL be refused
and closed with close code `CONFIG_WEB_WS_CLOSE_BUSY` (4001) and reason
`controller busy`. Frames from a socket that does not hold the slot SHALL be
ignored. The slot SHALL be freed when its socket closes. The main loop SHALL
log `web: controller connected`, `web: client refused` and
`web: controller disconnected` for these events.

#### Scenario: Second client refused

- **GIVEN** socket 5 holds the slot
- **WHEN** socket 6 opens
- **THEN** socket 6 is refused, socket 5 still holds the slot, and the next poll logs `web: client refused`

#### Scenario: Slot freed

- **GIVEN** socket 5 holds the slot
- **WHEN** socket 5 closes and then socket 6 opens
- **THEN** socket 6 holds the slot

#### Scenario: HIL: Second websocat refused

- **WHEN** a second `websocat ws://192.168.4.1/ws` connects while a first one is connected
- **THEN** the second is closed with code 4001 `controller busy` and the first keeps working

### Requirement: Drive and stop

The main loop SHALL apply the controller's latest valid command each pass: a
drive command sets the drive with `link_mgr_set_drive` while the link is up
and sets a zero drive while it is down; a stop command sends `STOP` at once
with `link_mgr_send_stop`. Only the main loop SHALL call `link_mgr`; the
server's task SHALL only store commands, under the HAL critical section, and
SHALL NOT log.

#### Scenario: Drive forwarded

- **GIVEN** the link is up and socket 5 holds the slot
- **WHEN** socket 5 sends `D 300 0 -100 0` and the main loop runs
- **THEN** the next DRIVE frame to the ATmega carries 300, 0, −100, 0

#### Scenario: Zero while the link is down

- **GIVEN** the link is down and the stored drive is 100, 0, 0, 0
- **WHEN** the controller sends `D 300 0 0 0` and the main loop runs
- **THEN** the next DRIVE frame carries all zeros

#### Scenario: Stop command

- **WHEN** the controller sends `S` and the main loop runs
- **THEN** one STOP frame is sent to the ATmega

#### Scenario: Server task stays quiet

- **WHEN** a socket opens and sends a drive command, without a main-loop pass
- **THEN** nothing is logged and nothing is written to the link UART

### Requirement: Control-loss stop

While a controller holds the slot, if no valid command has arrived for
`CONFIG_WEB_CONTROL_TIMEOUT_MS` (300 ms) the main loop SHALL send `STOP` once
and log `web: control timeout`; the next valid command resumes control. When
the controller's socket closes, the main loop SHALL send `STOP` and log
`web: controller disconnected`.

#### Scenario: Timeout

- **GIVEN** the controller's last command arrived at t = 0
- **WHEN** the main loop runs at t = 299, 300 and 400
- **THEN** no STOP is sent at 299, one STOP is sent at 300 with `web: control timeout` logged, and none at 400

#### Scenario: Commands keep it alive

- **WHEN** the controller sends a drive command every 50 ms for 1 s and the main loop runs every 10 ms
- **THEN** no STOP is sent

#### Scenario: Close stops

- **WHEN** the controller's socket closes and the main loop runs
- **THEN** one STOP frame is sent and `web: controller disconnected` is logged

#### Scenario: HIL: websocat stops typing

- **WHEN** a laptop drives the rover (wheels off the ground) with `websocat` and then stops sending, or quits
- **THEN** within about 300 ms the XIAO logs `web: control timeout` (or `web: controller disconnected`) and the wheels stop

### Requirement: Status push

While a controller holds the slot, the main loop SHALL send it the status JSON
with `"ctl":true` as a text frame every `CONFIG_WEB_STATUS_PUSH_MS` (500 ms).
Nothing SHALL be pushed while no controller is connected.

#### Scenario: Push every 500 ms

- **GIVEN** `web_server_init()` ran at t = 0 and socket 7 holds the slot
- **WHEN** `web_server_poll()` runs at t = 499 and at t = 500
- **THEN** nothing is sent at 499 and one text frame containing `"ctl":true` is sent to socket 7 at 500

#### Scenario: No controller, no push

- **WHEN** `web_server_poll()` runs at t = 500 with no controller
- **THEN** nothing is sent

#### Scenario: HIL: Status arrives

- **WHEN** `websocat ws://192.168.4.1/ws` is connected
- **THEN** it prints a status JSON with `"ctl":true` about twice a second
