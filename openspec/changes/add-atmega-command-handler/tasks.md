# Tasks

## 1. Transport

- [x] 1.1 Replace the stub in `firmware/atmega/include/uart_if.h` and `firmware/atmega/src/uart_if.cpp` with the transport from design D1, drop the `uart_if_poll()` call from `app_loop_once()` in `firmware/atmega/src/app.cpp`, delete `test_stubs_uart_if_init` from `firmware/atmega/test/test_stubs.cpp`, and add `firmware/atmega/test/test_uart_if.cpp` with the task 1.1 tests from design D4, registered in `firmware/atmega/test/test_main.cpp`; verify `tools/run-checks.sh atmega` passes.

## 2. Command handler

- [ ] 2.1 Add the design D2 constants to `firmware/atmega/include/config.h`, create `firmware/atmega/include/cmd_handler.h` and `firmware/atmega/src/cmd_handler.cpp` with init, dispatch and replies per design D2 (no timeout check, no logging yet), append `+<cmd_handler.cpp>` to `build_src_filter` in `firmware/atmega/platformio.ini`, and add `firmware/atmega/test/test_cmd_handler.cpp` with the task 2.1 tests from design D4, registered in `firmware/atmega/test/test_main.cpp`; verify `tools/run-checks.sh atmega` passes.
- [ ] 2.2 Add the motion timeout and the logging from design D2 to `firmware/atmega/src/cmd_handler.cpp`, and add the task 2.2 tests from design D4 to `firmware/atmega/test/test_cmd_handler.cpp`, registered in `firmware/atmega/test/test_main.cpp`; verify `tools/run-checks.sh atmega` passes.

## 3. App wiring

- [ ] 3.1 Wire `cmd_handler_init()` / `cmd_handler_poll()` into `firmware/atmega/src/app.cpp` per design D3 and update `test_app_init_logs_in_order` and `test_app_loop_once_does_not_wait` in `firmware/atmega/test/test_app.cpp`; verify `tools/run-checks.sh atmega --all-files` prints `VERIFY PASS` with flash ≤ 28672 B and RAM ≤ 1536 B.

## HIL checks (user)

- The debug log shows `cmd_handler: OK` and `ATmega firmware initialized — all subsystems ready`.
- With nothing connected to the link UART, the motors stay stopped and the log shows no `cmd` lines.
