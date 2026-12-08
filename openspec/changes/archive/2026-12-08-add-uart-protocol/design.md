# Design

## Context

Requires `add-xiao-foundation` and `add-atmega-foundation`. Both boards'
`platformio.ini` already pass `-I../shared`, and the XIAO
`src/CMakeLists.txt` already lists `../../shared`, so `#include "protocol.h"`
works on both boards with no build-file change. Both boards have a Unity
runner in `test/test_main.cpp`.

## Goals / Non-Goals

**Goals:**
- One `protocol.h` that both boards and C compile, unit-tested identically on
  both boards.

**Non-Goals:**
- Anything that sends or receives bytes: the transports (`uart_if`) come in
  `add-atmega-command-handler` and `add-xiao-link-manager`.

## Decisions

### D1. `firmware/shared/protocol.h` (C and C++, all functions `static inline`)

Guard `PROTOCOL_H`; wrap declarations in `extern "C"` under `__cplusplus`.
Includes only `<stdint.h>`, `<stddef.h>`, `<stdbool.h>`.

```c
#define PROTOCOL_START          0x7E
#define PROTOCOL_END            0x7E
#define PROTOCOL_MAX_PAYLOAD    16
#define PROTOCOL_FRAME_OVERHEAD 5      /* START LEN CMD CRC END */
#define PROTOCOL_MAX_FRAME      21
#define PROTOCOL_STAGE_SIZE     18     /* CMD + 16 payload + CRC */
#define PROTOCOL_VERSION        0x01
#define PROTOCOL_CRC_POLY       0x07
#define PROTOCOL_INTERBYTE_TIMEOUT_MS 10

#define PROTOCOL_CMD_HELLO      0x00   /* down, LEN 1 */
#define PROTOCOL_CMD_DRIVE      0x01   /* down, LEN 8 */
#define PROTOCOL_CMD_STOP       0x02   /* down, LEN 0 */
#define PROTOCOL_CMD_TELEMETRY  0x40   /* up,   LEN 5 */
#define PROTOCOL_CMD_HELLO_ACK  0x41   /* up,   LEN 2 */
#define PROTOCOL_CMD_ACK        0x80   /* up,   LEN 2 */
#define PROTOCOL_UPLINK_FIRST   0x40   /* cmd >= this is uplink */

#define PROTOCOL_LEN_HELLO 1
#define PROTOCOL_LEN_DRIVE 8
#define PROTOCOL_LEN_STOP 0
#define PROTOCOL_LEN_TELEMETRY 5
#define PROTOCOL_LEN_HELLO_ACK 2
#define PROTOCOL_LEN_ACK 2

#define PROTOCOL_STATUS_OK               0x00
#define PROTOCOL_STATUS_UNKNOWN_COMMAND  0x02
#define PROTOCOL_STATUS_RANGE_ERROR      0x03
#define PROTOCOL_STATUS_VERSION_MISMATCH 0x04

#define PROTOCOL_FLAG_MOTORS_ENABLED 0x01
#define PROTOCOL_FLAG_LINK_TIMEOUT   0x02
#define PROTOCOL_FLAG_OVERVOLTAGE    0x04
#define PROTOCOL_FLAG_UNDERVOLTAGE   0x08
#define PROTOCOL_FLAG_OVERCURRENT    0x10

#define PROTOCOL_DRIVE_MIN (-1000)
#define PROTOCOL_DRIVE_MAX 1000

typedef struct { int16_t thrust, strafe, yaw, gimbal; } protocol_drive_t;
typedef struct { uint16_t voltage_mv; int16_t current_ma; uint8_t flags; } protocol_telemetry_t;

typedef enum { PROTOCOL_STATE_WAIT_START, PROTOCOL_STATE_READ_LEN, PROTOCOL_STATE_READ_CMD,
               PROTOCOL_STATE_READ_PAYLOAD, PROTOCOL_STATE_READ_CRC, PROTOCOL_STATE_READ_END
} protocol_state_t;
typedef enum { PROTOCOL_PARSE_IGNORE,        /* byte outside a frame */
               PROTOCOL_PARSE_IN_PROGRESS,
               PROTOCOL_PARSE_FRAME_READY,   /* read with protocol_frame_*() */
               PROTOCOL_PARSE_ERROR          /* frame discarded */
} protocol_parse_result_t;
typedef struct { protocol_state_t state; uint8_t len; uint8_t index;
                 uint8_t stage[PROTOCOL_STAGE_SIZE]; } protocol_parser_t;

uint8_t  protocol_crc8(const uint8_t* data, size_t len);
size_t   protocol_build_frame(uint8_t cmd, const uint8_t* payload, uint8_t len,
                              uint8_t* out, size_t out_size);  /* wire size, or 0 if len > 16 or out too small */
void     protocol_parser_init(protocol_parser_t* p);
protocol_parse_result_t protocol_parse_byte(protocol_parser_t* p, uint8_t byte);
void     protocol_parser_timeout(protocol_parser_t* p);      /* back to WAIT_START */
bool     protocol_parser_busy(const protocol_parser_t* p);   /* state != WAIT_START */
uint8_t  protocol_frame_cmd(const protocol_parser_t* p);
uint8_t  protocol_frame_len(const protocol_parser_t* p);
const uint8_t* protocol_frame_payload(const protocol_parser_t* p);
void     protocol_put_u16(uint8_t* buf, uint16_t v);
uint16_t protocol_get_u16(const uint8_t* buf);
void     protocol_put_i16(uint8_t* buf, int16_t v);
int16_t  protocol_get_i16(const uint8_t* buf);
void     protocol_encode_drive(const protocol_drive_t* d, uint8_t* out8);
void     protocol_decode_drive(const uint8_t* in8, protocol_drive_t* d);
void     protocol_encode_telemetry(const protocol_telemetry_t* t, uint8_t* out5);
void     protocol_decode_telemetry(const uint8_t* in5, protocol_telemetry_t* t);
```

In `READ_LEN`, a value > 16 returns `PROTOCOL_PARSE_ERROR` and goes to
`WAIT_START`. In `READ_END`, the frame is ready only if the byte is 0x7E and
`protocol_crc8(stage, len + 1)` equals the received CRC; else ERROR. After
FRAME_READY or ERROR the state is `WAIT_START`. The stage keeps the last
frame until the next START.

The XIAO boot ROM prints its banner on GPIO43 (the XIAO's link TX) at every
reset, and it cannot be silenced without burning an eFuse. The ATmega
therefore sees a few hundred junk bytes whenever the XIAO resets; the parser's
resync on the next 0x7E (`test_protocol_resync_after_garbage`) covers this,
and a junk byte sequence cannot pass the CRC and END check as a DRIVE frame.

### D2. Tests

`test/test_protocol.cpp` and `test/test_protocol_c.c` are byte-identical on
both boards. Each test in `test_protocol.cpp` is registered with `RUN_TEST`
in that board's `test/test_main.cpp`, declared `void test_protocol_<name>(void);`
at the top of `test_main.cpp` like the existing tests.

| File | Tests |
| --- | --- |
| `test/test_protocol.cpp` | `test_protocol_crc8_check_value`, `test_protocol_round_trip_len0`, `test_protocol_round_trip_len8`, `test_protocol_round_trip_len16`, `test_protocol_build_rejects_len17`, `test_protocol_build_rejects_short_buffer`, `test_protocol_bad_crc_rejected`, `test_protocol_bad_end_rejected`, `test_protocol_len_over_max_resyncs`, `test_protocol_timeout_discards_partial`, `test_protocol_resync_after_garbage`, `test_protocol_i16_little_endian`, `test_protocol_drive_layout`, `test_protocol_telemetry_layout`, `test_protocol_compiles_as_c` |
| `test/test_protocol_c.c` | C file, no tests of its own: includes `protocol.h`, defines `int protocol_c_check(void)` returning `protocol_crc8((const uint8_t*)"123456789", 9)`. `test_protocol_compiles_as_c` declares it `extern "C" int protocol_c_check(void);` and asserts it returns 0xF4 |

Expected values (from the `uart-protocol` spec):
- `test_protocol_crc8_check_value`: CRC of ASCII `123456789` is 0xF4.
- `test_protocol_i16_little_endian`: −2 encodes as `FE FF`.
- `test_protocol_drive_layout`: {1000, −1000, 0, 1} encodes as `E8 03 18 FC 00 00 01 00`.
- `test_protocol_telemetry_layout`: {11800, −1500, 0x03} encodes as `18 2E 24 FA 03`.
- `test_protocol_timeout_discards_partial`: feed START, LEN 8, CMD and 3
  payload bytes, call `protocol_parser_timeout()`, then a full valid frame
  parses. (The 10 ms timing belongs to the transport, not the parser.)

15 new tests per board.

## Risks / Trade-offs

- [The header is unused until the next change] → accepted: it lets the
  protocol be reviewed and tested on its own.

## Open Questions

None.
