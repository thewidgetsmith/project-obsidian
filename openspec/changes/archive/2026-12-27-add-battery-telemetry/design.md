# Design

## Context

Requires `add-atmega-foundation`, `add-uart-protocol` and
`add-atmega-command-handler`. From them: `hal::adc_read` and
`mock::adc_inject` (the mock returns the injected value on every read),
`motor_init()` / `motor_stop()`, `uart_if_send`, `cmd_handler_is_timed_out()`,
`protocol_encode_telemetry`, and the `telemetry_init()` / `telemetry_poll()`
stubs that `app.cpp` already calls (`app_loop_once()` is
`cmd_handler_poll(); telemetry_poll();`). ADC channels:
`CONFIG_ADC_VOLTAGE_CHANNEL` and `CONFIG_ADC_CURRENT_CHANNEL` in
`firmware/atmega/include/config.h` (values from `docs/hardware/`).

## Goals / Non-Goals

**Goals:**
- Pure integer conversion and flag functions, unit-tested at their boundaries.
- A telemetry schedule testable with the mock clock.

**Non-Goals:**
- Any reaction to the flags (that belongs to a later safety change).

## Decisions

### D1. `motor_outputs_enabled()` — `firmware/atmega/include/motor.h`, `src/motor.cpp`

```cpp
bool motor_outputs_enabled();   // true when OE was last written low
```

A file-static `bool outputs_enabled` is set false where `motor_init()` writes
OE high (step 1) and true where it writes OE low (step 4). `motor_stop()`
does not touch OE or the flag.

### D2. Telemetry — `firmware/atmega/include/telemetry.h`, `src/telemetry.cpp`

```cpp
bool     telemetry_init();                            // last_send_ms = now; returns true
void     telemetry_poll();                            // if now - last_send_ms >= period: sample, send
uint16_t telemetry_voltage_mv(uint16_t raw_avg);
int16_t  telemetry_current_ma(uint16_t raw_avg);
uint8_t  telemetry_flags(uint16_t voltage_mv, int16_t current_ma, bool motors_enabled, bool link_timeout);
```

Conversions (from the `battery-telemetry` spec), with `uint32_t` / `int32_t`
intermediates in this order so nothing overflows:
- `voltage_mv = ((uint32_t)raw * CONFIG_ADC_REF_MV / 1024) * CONFIG_BATT_VDIV_RATIO_X1000 / 1000`
- `current_ma = ((int32_t)raw - CONFIG_BATT_CURRENT_OFFSET_RAW) * 78125 / (16 * CONFIG_BATT_CURRENT_MV_PER_A)`
  (C division truncates toward zero, so 412 → −4882)

Flags: `PROTOCOL_FLAG_MOTORS_ENABLED` if `motors_enabled`;
`PROTOCOL_FLAG_LINK_TIMEOUT` if `link_timeout`; `PROTOCOL_FLAG_OVERVOLTAGE`
if `voltage_mv > CONFIG_BATT_OVERVOLT_MV`; `PROTOCOL_FLAG_UNDERVOLTAGE` if
`voltage_mv < CONFIG_BATT_UNDERVOLT_MV`; `PROTOCOL_FLAG_OVERCURRENT` if
`current_ma > CONFIG_BATT_OVERCURRENT_MA`. Bits 5–7 are never set.

`telemetry_poll()` (task 2.2), when `now - last_send_ms >= CONFIG_TELEMETRY_PERIOD_MS`:
1. `last_send_ms = now` (the next frame is one period later, not catch-up).
2. 8 iterations of `adc_read(CONFIG_ADC_VOLTAGE_CHANNEL)` then
   `adc_read(CONFIG_ADC_CURRENT_CHANNEL)`, each summed in a `uint32_t`;
   each average is `sum >> 3`.
3. Convert, compute flags with `motor_outputs_enabled()` and
   `cmd_handler_is_timed_out()`, encode with `protocol_encode_telemetry` and
   send with `uart_if_send(PROTOCOL_CMD_TELEMETRY, payload, PROTOCOL_LEN_TELEMETRY)`.
Telemetry writes no log lines.

Config additions in `firmware/atmega/include/config.h` (task 2.1):
`CONFIG_TELEMETRY_PERIOD_MS 100`, `CONFIG_ADC_REF_MV 5000`,
`CONFIG_BATT_VDIV_RATIO_X1000 3000`, `CONFIG_BATT_CURRENT_OFFSET_RAW 512`,
`CONFIG_BATT_CURRENT_MV_PER_A 100`, `CONFIG_BATT_OVERVOLT_MV 13000`,
`CONFIG_BATT_UNDERVOLT_MV 10500`, `CONFIG_BATT_OVERCURRENT_MA 10000`
(divider and sensor values are placeholders until HIL calibration).

### D3. Tests (Unity, env `test_atmega328p`)

Every test is registered with `RUN_TEST` in `test/test_main.cpp`. The
foundation test `test_stubs_telemetry_init` stays valid (init still returns
true).

| Task | File | Tests |
| --- | --- | --- |
| 1.1 | `test/test_motor.cpp` | `test_motor_outputs_enabled_after_init` |
| 2.1 | `test/test_telemetry.cpp` | `test_telemetry_voltage_conversion`, `test_telemetry_current_conversion`, `test_telemetry_current_negative`, `test_telemetry_flags_undervoltage_timeout`, `test_telemetry_flags_overvoltage`, `test_telemetry_flags_overcurrent`, `test_telemetry_flags_boundaries` |
| 2.2 | `test/test_telemetry.cpp` | `test_telemetry_averages_8_samples`, `test_telemetry_sends_at_10hz` |

Notes (values from the `battery-telemetry` spec):
- `test_motor_outputs_enabled_after_init`: after `motor_init()` → true.
- `test_telemetry_voltage_conversion`: raw 512 → 7500.
- `test_telemetry_current_conversion`: raw 612 → 4882.
- `test_telemetry_current_negative`: raw 412 → −4882.
- `test_telemetry_flags_undervoltage_timeout`: (10000, 0, true, true) → 0x0B.
- `test_telemetry_flags_overvoltage`: (13001, 0, false, false) → 0x04.
- `test_telemetry_flags_overcurrent`: (12000, 10001, false, false) → 0x10.
- `test_telemetry_flags_boundaries`: (13000, 10000, false, false) → 0x00.
- `test_telemetry_averages_8_samples`: `adc_inject` 500 on the voltage
  channel and 512 on the current channel, `telemetry_init()` at t = 0, poll at
  t = 100 → one 10-byte TELEMETRY frame whose decoded voltage equals
  `telemetry_voltage_mv(500)` (7323) and current is 0. Don't assert the flags
  (they depend on other modules' state).
- `test_telemetry_sends_at_10hz`: `telemetry_init()` at t = 0, then poll every
  1 ms for t = 1..350; after each poll, if `mock::uart_tx_len()` grew, record
  t. Expect exactly 3 frames, at t = 100, 200 and 300.

## Risks / Trade-offs

- [Conversion constants are placeholders] → calibrated during HIL; only
  `config.h` changes.
- [16 ADC reads every 100 ms, ~1.8 ms of loop time] → acceptable at a 10 ms
  loop period.

## Open Questions

None.
