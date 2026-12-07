# Proposal

## Why

The two MCUs have no data path yet. Before either board can send or receive
anything, both need one agreed definition of the wire format: framing, CRC,
command IDs, payload layouts and a parser that recovers from line noise. This
change adds only that definition and proves it with host tests on both
boards. It is the first of four changes that together make the UART link
(roadmap 003).

## What Changes

- Add `firmware/shared/protocol.h`: the single, header-only, C-compatible
  definition of the wire protocol (frame format, CRC-8, command IDs, status
  codes, flags, payload encoders, byte-wise parser).
- Add the same protocol tests to both boards' host test suites, plus a C
  translation unit that proves the header compiles as C.

## Capabilities

### New Capabilities

- `uart-protocol`: wire format, CRC, command set, payload layouts, parser
  behavior and versioning shared by both boards.

### Modified Capabilities

None. (Depends on `add-xiao-foundation` and `add-atmega-foundation` being
archived: it adds tests to their test suites.)

## Impact

- New: `firmware/shared/protocol.h`, `firmware/{xiao,atmega}/test/test_protocol.cpp`,
  `firmware/{xiao,atmega}/test/test_protocol_c.c`.
- Changed: both boards' `test/test_main.cpp` (test registration).
- No firmware behavior changes: no module uses the header yet.
- No new third-party dependencies.
- Out of scope, and the change that picks it up:
  - The transport and command handling on the ATmega: `add-atmega-command-handler`.
  - The transport and link manager on the XIAO: `add-xiao-link-manager`.
  - Battery sampling and the telemetry stream: `add-battery-telemetry`.
  - Per-wheel feedback, kinematics, servo output, LED/IO commands,
    retransmission, baud negotiation: later roadmap features. Their command
    IDs stay reserved.
- HIL (user): none in this change. The "HIL: Link wiring" scenario of
  `uart-protocol` needs both ends of the link and is checked by the handshake
  HIL check of `add-xiao-link-manager`.
