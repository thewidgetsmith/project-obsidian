# Spec Delta

## ADDED Requirements

### Requirement: Drive frames

The page SHALL send drive commands as `D <thrust> <strafe> <yaw> <gimbal>`,
each a whole number limited to ±1000 (`PROTOCOL_DRIVE_MAX` in
`firmware/shared/protocol.h`), with missing or non-numeric values sent as 0,
and the stop command as `S`.

#### Scenario: Frame format

- **WHEN** a frame is built for thrust 500, strafe 0, yaw −200, gimbal 0, and another for thrust 1500, strafe −1001, yaw 12.7, gimbal −0.4
- **THEN** they are `D 500 0 -200 0` and `D 1000 -1000 12 0`

#### Scenario: Limit matches the protocol

- **WHEN** a host test reads `PROTOCOL_DRIVE_MIN` and `PROTOCOL_DRIVE_MAX` from `firmware/shared/protocol.h`
- **THEN** they are the page's −1000 and 1000

### Requirement: Drive state

The page SHALL keep one drive state of four axes that accepts any mix of
non-zero axes. While any axis is non-zero it SHALL send `D` at once and then
every 100 ms. On release, or when every axis is set to 0, it SHALL stop
sending and send one `S`; releasing while idle SHALL send nothing.

#### Scenario: Combined axes

- **WHEN** the drive state is set to thrust 400, strafe −200 and yaw 150
- **THEN** the page sends `D 400 -200 150 0`, and again every 100 ms

#### Scenario: Release

- **GIVEN** the drive state is driving
- **WHEN** it is released twice
- **THEN** sending stops and exactly one `S` is sent

### Requirement: Drive buttons

The page SHALL show six press-and-hold buttons: Forward and Back (thrust
±speed), Strafe left and Strafe right (strafe ∓/±speed), Turn left and Turn
right (yaw ∓/±speed), always with gimbal 0, following "Drive axes" in
`GLOSSARY.md`. The last pressed button still held SHALL win; releasing it
SHALL return to the one still held, and releasing the last SHALL release the
drive. They SHALL work only while this page holds the controller slot.

#### Scenario: Last press wins

- **WHEN** Forward is held, Turn right is pressed, Turn right is released and Forward is released, at speed 300
- **THEN** the drive is set to thrust 300, then yaw 300, then thrust 300, then released

#### Scenario: Disabled without the controller slot

- **WHEN** a button is pressed while the socket is not open
- **THEN** nothing is sent

#### Scenario: HIL: Frames on a laptop

- **WHEN** each button is held in turn at speed 300 on a laptop, with the browser's WebSocket frame view open
- **THEN** Forward sends `D 300 0 0 0`, Back `D -300 0 0 0`, Strafe left `D 0 -300 0 0`, Strafe right `D 0 300 0 0`, Turn left `D 0 0 -300 0` and Turn right `D 0 0 300 0` about every 100 ms, and each release sends one `S`

### Requirement: Speed slider

A speed slider from 0 to 1000 in steps of 50 SHALL set the buttons' value.
It SHALL start at 300 every time the page loads, and moving it while a
button is held SHALL apply the new speed at once.

#### Scenario: Speed change while held

- **WHEN** Forward is held at speed 300 and the speed becomes 500
- **THEN** the drive is set to thrust 500

### Requirement: STOP bar

A STOP bar SHALL stay pinned to the bottom of the screen, always enabled.
Tapping it SHALL release every button and send `S`, whether or not the
rover was driving.

#### Scenario: Stop while idle

- **WHEN** STOP is tapped while not driving
- **THEN** one `S` is sent

#### Scenario: HIL: STOP on phones

- **WHEN** the page is open on an Android phone and an iPhone in portrait
- **THEN** the STOP bar is visible at the bottom without scrolling and not covered by the system's home indicator

### Requirement: Failsafe release

The page SHALL release the drive when the window loses focus, the page is
hidden or left, a button's touch is cancelled or loses pointer capture, the
socket leaves the open state, or the settings dialog opens.

#### Scenario: Window events

- **WHEN** the window gets `blur`, then `pagehide`, then the document fires `visibilitychange` while visible and again while hidden
- **THEN** the drive is released three times

#### Scenario: Touch cancelled

- **WHEN** a held button gets `pointercancel` or `lostpointercapture`
- **THEN** that button is released

#### Scenario: HIL: Leaving the page while driving

- **WHEN** Forward is held and the laptop switches tab, or the phone's home gesture is used, or the settings cog is tapped
- **THEN** `S` is sent and no `D` follows
