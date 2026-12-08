# Tasks

## 1. Transport

- [x] 1.1 Replace the stub in `firmware/xiao/include/uart_if.h` and `firmware/xiao/src/uart_if.cpp` with the transport from design D1, drop the `uart_if_poll()` call from `app_loop_once()` in `firmware/xiao/src/app.cpp`, delete `test_stubs_uart_if_init` from `firmware/xiao/test/test_stubs.cpp`, and add `firmware/xiao/test/test_uart_if.cpp` with the task 1.1 tests from design D4, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes.

## 2. Link manager

- [x] 2.1 Add the design D2 constants to `firmware/xiao/include/config.h`, create `firmware/xiao/include/link_mgr.h` and `firmware/xiao/src/link_mgr.cpp` per design D2 without step 1 of `link_mgr_poll()` (send side only), append `+<link_mgr.cpp>` to `build_src_filter` in `firmware/xiao/platformio.ini`, and add `firmware/xiao/test/test_link_mgr.cpp` with the `take_tx_frames` helper and the task 2.1 tests from design D4, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes.
- [x] 2.2 Add step 1 of `link_mgr_poll()` (receive, mismatch, battery) and `link_mgr_get_battery` per design D2 to `firmware/xiao/src/link_mgr.cpp`, and add the task 2.2 tests from design D4 to `firmware/xiao/test/test_link_mgr.cpp`, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes.

- [x] 2.3 Add the telemetry log (step 5 of `link_mgr_poll()`, the `telemetry_count` and `last_telemetry_log_ms` state and `CONFIG_LINK_TELEMETRY_LOG_MS`) per design D2 to `firmware/xiao/src/link_mgr.cpp` and `firmware/xiao/include/config.h`, and add the task 2.3 test from design D4 to `firmware/xiao/test/test_link_mgr.cpp`, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes.

## 3. App wiring

- [ ] 3.1 Wire `link_mgr_init()` / `link_mgr_poll()` into `firmware/xiao/src/app.cpp` per design D3 and update `test_app_init_logs_in_order` and `test_app_loop_once_does_not_wait` in `firmware/xiao/test/test_app.cpp`; verify `tools/run-checks.sh xiao --all-files` prints `VERIFY PASS`.

## HIL checks (user)

With `add-atmega-command-handler` flashed on the ATmega and both boards wired per the hardware pages:

- The XIAO log shows `link up` within 1 s of both boards being powered, in either power-up order.
- The ATmega debug log shows `cmd 01` lines about 10 times a second and `ack 01 00` lines (DRIVE at ~100 Hz, acknowledged).
- Unplugging the UART wires: `link down` within ~500 ms; reconnecting: `link up` within 1 s.
- Power-cycling either board brings the link back up without resetting the other.
- Holding the XIAO in reset while the link is up: the ATmega debug log shows `motion timeout` and the motors stay stopped.
