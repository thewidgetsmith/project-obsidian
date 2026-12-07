# Tasks

## 1. Project skeleton

- [x] 1.1 Create `firmware/atmega/platformio.ini` and `firmware/atmega/.cppcheck-suppressions` exactly as in design D1, `firmware/atmega/include/config.h` per design D5, and a minimal `firmware/atmega/src/main.cpp` with empty `setup()`/`loop()`; verify `tools/build-firmware.sh atmega` passes.

## 2. Utils

- [x] 2.1 Create `firmware/atmega/include/utils/utils.h` and `firmware/atmega/src/utils/utils.cpp` per design D4 (`log_println_P` writes through `obsidian::hal::log_write`); verify `tools/build-firmware.sh atmega` passes.
- [x] 2.2 Create `firmware/atmega/include/hal/hal.h` (declarations only, design D2), `firmware/atmega/test/test_mock_hal.h` and `firmware/atmega/test/test_mock_hal.cpp` per design D3, `firmware/atmega/test/test_main.cpp` (Unity runner; `setUp()` calls `mock::reset()`), and `firmware/atmega/test/test_utils.cpp` with the `test_utils_*` tests from design D8; verify `tools/run-checks.sh atmega` passes with 10 tests.

## 3. HAL

- [ ] 3.1 Create `firmware/atmega/src/hal/hal.cpp` (real Arduino implementation, design D2) and `firmware/atmega/test/test_hal.cpp` with the `test_hal_*` tests from design D8; verify `tools/run-checks.sh atmega` passes with 19 tests.

## 4. Motor safe state

- [ ] 4.1 Create `firmware/atmega/include/motor.h` and `firmware/atmega/src/motor.cpp` per design D6, and `firmware/atmega/test/test_motor.cpp` with the `test_motor_*` tests from design D8; verify `tools/run-checks.sh atmega` passes with 24 tests.

## 5. Stubs and boot sequence

- [ ] 5.1 Create `firmware/atmega/include/telemetry.h`, `firmware/atmega/src/telemetry.cpp`, `firmware/atmega/include/uart_if.h`, `firmware/atmega/src/uart_if.cpp` per design D7, and `firmware/atmega/test/test_stubs.cpp` with the `test_stubs_*` tests from design D8; verify `tools/run-checks.sh atmega` passes with 26 tests.
- [ ] 5.2 Create `firmware/atmega/include/app.h` and `firmware/atmega/src/app.cpp` per design D7, replace `firmware/atmega/src/main.cpp` with the D7 `setup()`/`loop()`, and add `firmware/atmega/test/test_app.cpp` with the `test_app_*` tests from design D8, registered in `firmware/atmega/test/test_main.cpp`; verify `tools/run-checks.sh atmega --all-files` prints `VERIFY PASS` with 33 tests and the build line shows flash ≤ 28672 B and RAM ≤ 1536 B.
- [ ] 5.3 Update `docs/reference/layout-atmega.md` per design D9; verify `tools/run-checks.sh atmega` passes.

## HIL checks (user)

- Firmware boots and prints init status on the debug log port (USB-serial adapter on D2 and GND, 115200 baud).
- Nothing but protocol frames leaves D1 (no log text on the XIAO link).
- No motor moves or twitches at power-up, at reset, or after upload.
- All stubs initialize without a reset loop.
- Console shows `ATmega firmware initialized — all subsystems ready`.
- Main loop runs for at least 60 s with no reset.

## Workflow follow-up

- Archive after the user confirms the HIL checks.
