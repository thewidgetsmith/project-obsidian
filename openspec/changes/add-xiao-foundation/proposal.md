# Proposal

## Why

`firmware/xiao/` is empty after the clean-slate restart. Every XIAO feature
(camera streaming, web UI, intercom, joystick handling, the UART link) needs a
project that builds, a hardware abstraction that host tests can mock, and a
non-blocking main loop to hang off. This change provides that foundation.

## What Changes

- Create the PlatformIO/ESP-IDF project `firmware/xiao/` following
  `docs/reference/layout-xiao.md`: board env `xiao_esp32s3`, host test env
  `test_xiao_esp32s3`, clang-tidy config, a partition table with a core-dump
  partition.
- Add `obsidian::hal` (time, log output, link UART) with a real ESP-IDF
  implementation and a host mock that records and injects state, including
  captured log output.
- Set the rule for code that needs ESP-IDF beyond the HAL: it goes in a thin
  `src/<module>_idf.cpp` adapter, compiled only on the board, so module logic
  still builds and is tested on the host. `docs/reference/layout-xiao.md`
  records the rule.
- Add `obsidian::utils` (logging, bit helpers, clamping, hex/decimal
  formatting).
- Add `config.h` with `CONFIG_*` tunables and pin macros matching
  the "Firmware Assignments" table in `docs/hardware/xiao-esp32s3-sense.md`.
- Add stub modules `wifi_mgr` (init returns true) and `uart_if` (init opens
  the link UART).
- Add `app` (`app_init`, `app_loop_once`, `app_format_summary`): the boot
  sequence and one loop pass, host-tested. `app_main` in `main.cpp` only calls
  them and yields at least one tick per pass.

## Capabilities

### New Capabilities

- `xiao-hal`: the XIAO hardware abstraction contract, the ESP-IDF boundary and
  the host mock.
- `xiao-runtime`: the XIAO build, boot sequence, main loop, utilities and
  module stubs.

### Modified Capabilities

None.

## Impact

- New tree `firmware/xiao/`; `tools/run-checks.sh xiao` stops skipping the lint,
  build and test steps. `docs/reference/layout-xiao.md` gains the adapter
  rule and `app`, and loses `data/`.
- No new third-party dependencies (ESP-IDF components and PlatformIO's
  bundled Unity only).
- Out of scope, and the change that picks it up:
  - Wi-Fi behavior and the web server: roadmap 004 (`add-wifi-server`).
  - Web assets and how they are stored (embedded vs. a filesystem
    partition): roadmap 005; `data/` is not created here.
  - The UART protocol, framing and link manager: `add-uart-protocol` and
    `add-xiao-link-manager`.
  - Camera, audio and SD: their roadmap items.
- HIL (user): boots and prints init status on the USB console; `wifi_mgr` and
  `uart_if` report `OK` without panic; console shows
  `XIAO firmware initialized — all subsystems ready`; main loop runs ≥ 60 s
  with no reset or watchdog message; no core dump is reported after boot.
