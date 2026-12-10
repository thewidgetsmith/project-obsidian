# Tasks

## 1. Motor flag

- [x] 1.1 Add `motor_outputs_enabled()` per design D1 to `firmware/atmega/include/motor.h` and `firmware/atmega/src/motor.cpp`, and add `test_motor_outputs_enabled_after_init` to `firmware/atmega/test/test_motor.cpp`, registered in `firmware/atmega/test/test_main.cpp`; verify `tools/run-checks.sh atmega` passes.

## 2. Telemetry

- [ ] 2.1 Add the design D2 constants to `firmware/atmega/include/config.h`, add `telemetry_voltage_mv`, `telemetry_current_ma` and `telemetry_flags` per design D2 to `firmware/atmega/include/telemetry.h` and `firmware/atmega/src/telemetry.cpp` (leave `telemetry_init` / `telemetry_poll` as they are), and add `firmware/atmega/test/test_telemetry.cpp` with the task 2.1 tests from design D3, registered in `firmware/atmega/test/test_main.cpp`; verify `tools/run-checks.sh atmega` passes.
- [ ] 2.2 Replace the `telemetry_init` / `telemetry_poll` stubs in `firmware/atmega/src/telemetry.cpp` with the sampling and sending from design D2, and add the task 2.2 tests from design D3 to `firmware/atmega/test/test_telemetry.cpp`, registered in `firmware/atmega/test/test_main.cpp`; verify `tools/run-checks.sh atmega --all-files` prints `VERIFY PASS` with flash ≤ 28672 B and RAM ≤ 1536 B.

## HIL checks (user)

With `add-xiao-link-manager` on the XIAO and the link up:

- The XIAO console shows a `telemetry 10 …` line about once a second (TELEMETRY at 10 Hz).
- The voltage in those lines is within ±5 % of a multimeter at the pack (adjust the `CONFIG_BATT_*` values in `firmware/atmega/include/config.h` to calibrate).
- The flags in those lines have MOTORS_ENABLED (0x01) set and LINK_TIMEOUT (0x02) clear.
