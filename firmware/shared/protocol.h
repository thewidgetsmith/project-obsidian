/**
 * @file protocol.h
 * @brief UART wire protocol between the XIAO ESP32-S3 and the ATmega328P.
 *
 * Single source of truth for framing, CRC-8, payload layouts and the
 * byte-wise parser. Header-only, C-compatible, all functions `static inline`.
 * Frame: START(0x7E) LEN CMD PAYLOAD[LEN] CRC END(0x7E); wire size 5 + LEN.
 * CRC-8 covers CMD and PAYLOAD: polynomial 0x07, init 0x00, no reflection,
 * no final XOR. Multi-byte fields are little-endian two's complement.
 */
#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// ─── Constants ───

#define PROTOCOL_START 0x7E
#define PROTOCOL_END 0x7E
#define PROTOCOL_MAX_PAYLOAD 16
#define PROTOCOL_FRAME_OVERHEAD 5 /* START LEN CMD CRC END */
#define PROTOCOL_MAX_FRAME 21
#define PROTOCOL_STAGE_SIZE 18 /* CMD + 16 payload + CRC */
#define PROTOCOL_VERSION 0x01
#define PROTOCOL_CRC_POLY 0x07
#define PROTOCOL_INTERBYTE_TIMEOUT_MS 10

#define PROTOCOL_CMD_HELLO 0x00     /* down, LEN 1 */
#define PROTOCOL_CMD_DRIVE 0x01     /* down, LEN 8 */
#define PROTOCOL_CMD_STOP 0x02      /* down, LEN 0 */
#define PROTOCOL_CMD_TELEMETRY 0x40 /* up,   LEN 5 */
#define PROTOCOL_CMD_HELLO_ACK 0x41 /* up,   LEN 2 */
#define PROTOCOL_CMD_ACK 0x80       /* up,   LEN 2 */
#define PROTOCOL_UPLINK_FIRST 0x40  /* cmd >= this is uplink */

#define PROTOCOL_LEN_HELLO 1
#define PROTOCOL_LEN_DRIVE 8
#define PROTOCOL_LEN_STOP 0
#define PROTOCOL_LEN_TELEMETRY 5
#define PROTOCOL_LEN_HELLO_ACK 2
#define PROTOCOL_LEN_ACK 2

#define PROTOCOL_STATUS_OK 0x00
#define PROTOCOL_STATUS_UNKNOWN_COMMAND 0x02
#define PROTOCOL_STATUS_RANGE_ERROR 0x03
#define PROTOCOL_STATUS_VERSION_MISMATCH 0x04

#define PROTOCOL_FLAG_MOTORS_ENABLED 0x01
#define PROTOCOL_FLAG_LINK_TIMEOUT 0x02
#define PROTOCOL_FLAG_OVERVOLTAGE 0x04
#define PROTOCOL_FLAG_UNDERVOLTAGE 0x08
#define PROTOCOL_FLAG_OVERCURRENT 0x10

#define PROTOCOL_DRIVE_MIN (-1000)
#define PROTOCOL_DRIVE_MAX 1000

// ─── Types ───

typedef struct {
    int16_t thrust, strafe, yaw, gimbal;
} protocol_drive_t;
typedef struct {
    uint16_t voltage_mv;
    int16_t current_ma;
    uint8_t flags;
} protocol_telemetry_t;

typedef enum {
    PROTOCOL_STATE_WAIT_START,
    PROTOCOL_STATE_READ_LEN,
    PROTOCOL_STATE_READ_CMD,
    PROTOCOL_STATE_READ_PAYLOAD,
    PROTOCOL_STATE_READ_CRC,
    PROTOCOL_STATE_READ_END
} protocol_state_t;
typedef enum {
    PROTOCOL_PARSE_IGNORE, /* byte outside a frame */
    PROTOCOL_PARSE_IN_PROGRESS,
    PROTOCOL_PARSE_FRAME_READY, /* read with protocol_frame_*() */
    PROTOCOL_PARSE_ERROR        /* frame discarded */
} protocol_parse_result_t;
typedef struct {
    protocol_state_t state;
    uint8_t len;
    uint8_t index;
    uint8_t stage[PROTOCOL_STAGE_SIZE];
} protocol_parser_t;

// ─── CRC-8 ───

/**
 * @brief CRC-8 over `data`: polynomial 0x07, initial value 0x00, no
 *        reflection, no final XOR.
 * @param data  bytes to checksum.
 * @param len   number of bytes.
 * @return the CRC-8 value.
 */
static inline uint8_t protocol_crc8(const uint8_t* data, size_t len) {
    uint8_t crc = 0x00;
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t bit = 0; bit < 8; bit++) {
            if ((crc & 0x80U) != 0U) {
                crc = (uint8_t)((crc << 1) ^ PROTOCOL_CRC_POLY);
            } else {
                crc = (uint8_t)(crc << 1);
            }
        }
    }
    return crc;
}

// ─── Frame building ───

/**
 * @brief Build a frame: START LEN CMD PAYLOAD[LEN] CRC END.
 * @param cmd      command ID.
 * @param payload  payload bytes (may be NULL when len is 0).
 * @param len      payload length, 0..16.
 * @param out      buffer for the frame.
 * @param out_size size of `out` in bytes.
 * @return the wire size (5 + len), or 0 if len > 16 or out is too small.
 */
static inline size_t protocol_build_frame(uint8_t cmd, const uint8_t* payload, uint8_t len,
                                          uint8_t* out, size_t out_size) {
    if (len > PROTOCOL_MAX_PAYLOAD || out_size < (size_t)PROTOCOL_FRAME_OVERHEAD + len) {
        return 0;
    }
    out[0] = PROTOCOL_START;
    out[1] = len;
    out[2] = cmd;
    for (uint8_t i = 0; i < len; i++) {
        out[3 + i] = payload[i];
    }
    out[3 + len] = protocol_crc8(&out[2], (size_t)len + 1U);
    out[4 + len] = PROTOCOL_END;
    return (size_t)PROTOCOL_FRAME_OVERHEAD + len;
}

// ─── Parser ───

/**
 * @brief Reset a parser to waiting for START.
 * @param p  parser to initialise.
 */
static inline void protocol_parser_init(protocol_parser_t* p) {
    p->state = PROTOCOL_STATE_WAIT_START;
    p->len = 0;
    p->index = 0;
}

/**
 * @brief Feed one byte to the parser.
 *
 * In READ_LEN a LEN > 16 returns PROTOCOL_PARSE_ERROR and goes to
 * WAIT_START. In READ_END the frame is ready only if the byte is 0x7E and
 * protocol_crc8(stage, len + 1) equals the received CRC; else ERROR. After
 * FRAME_READY or ERROR the state is WAIT_START. The stage keeps the last
 * frame until the next START.
 * @param p    parser.
 * @param byte the received byte.
 * @return PROTOCOL_PARSE_IGNORE, PROTOCOL_PARSE_IN_PROGRESS,
 *         PROTOCOL_PARSE_FRAME_READY or PROTOCOL_PARSE_ERROR.
 */
static inline protocol_parse_result_t protocol_parse_byte(protocol_parser_t* p, uint8_t byte) {
    switch (p->state) {
        case PROTOCOL_STATE_WAIT_START:
            if (byte == PROTOCOL_START) {
                p->state = PROTOCOL_STATE_READ_LEN;
                p->len = 0;
                p->index = 0;
            }
            return PROTOCOL_PARSE_IGNORE;

        case PROTOCOL_STATE_READ_LEN:
            if (byte > PROTOCOL_MAX_PAYLOAD) {
                p->state = PROTOCOL_STATE_WAIT_START;
                return PROTOCOL_PARSE_ERROR;
            }
            p->len = byte;
            p->index = 0;
            p->state = PROTOCOL_STATE_READ_CMD;
            return PROTOCOL_PARSE_IN_PROGRESS;

        case PROTOCOL_STATE_READ_CMD:
            p->stage[p->index++] = byte;
            p->state = (p->len == 0) ? PROTOCOL_STATE_READ_CRC : PROTOCOL_STATE_READ_PAYLOAD;
            return PROTOCOL_PARSE_IN_PROGRESS;

        case PROTOCOL_STATE_READ_PAYLOAD:
            p->stage[p->index++] = byte;
            if (p->index == p->len + 1U) {
                p->state = PROTOCOL_STATE_READ_CRC;
            }
            return PROTOCOL_PARSE_IN_PROGRESS;

        case PROTOCOL_STATE_READ_CRC:
            p->stage[p->index++] = byte;
            p->state = PROTOCOL_STATE_READ_END;
            return PROTOCOL_PARSE_IN_PROGRESS;

        case PROTOCOL_STATE_READ_END:
        default:
            if (byte == PROTOCOL_END &&
                p->stage[p->len + 1U] == protocol_crc8(p->stage, (size_t)p->len + 1U)) {
                p->state = PROTOCOL_STATE_WAIT_START;
                return PROTOCOL_PARSE_FRAME_READY;
            }
            p->state = PROTOCOL_STATE_WAIT_START;
            return PROTOCOL_PARSE_ERROR;
    }
}

/**
 * @brief Discard a partial frame: back to WAIT_START.
 * @param p  parser with a timed-out partial frame.
 */
static inline void protocol_parser_timeout(protocol_parser_t* p) {
    p->state = PROTOCOL_STATE_WAIT_START;
}

/**
 * @brief Whether the parser is mid-frame.
 * @param p  parser to query.
 * @return true if state != WAIT_START.
 */
static inline bool protocol_parser_busy(const protocol_parser_t* p) {
    return p->state != PROTOCOL_STATE_WAIT_START;
}

/**
 * @brief CMD of the last completed frame.
 * @param p  parser holding a FRAME_READY frame.
 * @return the command ID.
 */
static inline uint8_t protocol_frame_cmd(const protocol_parser_t* p) {
    return p->stage[0];
}

/**
 * @brief LEN of the last completed frame.
 * @param p  parser holding a FRAME_READY frame.
 * @return the payload length.
 */
static inline uint8_t protocol_frame_len(const protocol_parser_t* p) {
    return p->len;
}

/**
 * @brief Payload of the last completed frame.
 * @param p  parser holding a FRAME_READY frame.
 * @return pointer to the payload bytes (empty when len is 0).
 */
static inline const uint8_t* protocol_frame_payload(const protocol_parser_t* p) {
    return &p->stage[1];
}

// ─── Little-endian u16/i16 helpers ───

/**
 * @brief Write a u16 little-endian into `buf`.
 * @param buf  2-byte destination.
 * @param v    value to write.
 */
static inline void protocol_put_u16(uint8_t* buf, uint16_t v) {
    buf[0] = (uint8_t)(v & 0xFFU);
    buf[1] = (uint8_t)((v >> 8) & 0xFFU);
}

/**
 * @brief Read a little-endian u16 from `buf`.
 * @param buf  2-byte source.
 * @return the value.
 */
static inline uint16_t protocol_get_u16(const uint8_t* buf) {
    return (uint16_t)((uint16_t)buf[0] | (uint16_t)((uint16_t)buf[1] << 8));
}

/**
 * @brief Write an i16 little-endian two's complement into `buf`.
 * @param buf  2-byte destination.
 * @param v    value to write.
 */
static inline void protocol_put_i16(uint8_t* buf, int16_t v) {
    protocol_put_u16(buf, (uint16_t)v);
}

/**
 * @brief Read a little-endian two's complement i16 from `buf`.
 * @param buf  2-byte source.
 * @return the value.
 */
static inline int16_t protocol_get_i16(const uint8_t* buf) {
    return (int16_t)protocol_get_u16(buf);
}

// ─── DRIVE payload ───

/**
 * @brief Encode a DRIVE payload: i16 thrust, strafe, yaw, gimbal,
 *        little-endian two's complement.
 * @param d     values to encode.
 * @param out8  8-byte destination.
 */
static inline void protocol_encode_drive(const protocol_drive_t* d, uint8_t* out8) {
    protocol_put_i16(&out8[0], d->thrust);
    protocol_put_i16(&out8[2], d->strafe);
    protocol_put_i16(&out8[4], d->yaw);
    protocol_put_i16(&out8[6], d->gimbal);
}

/**
 * @brief Decode a DRIVE payload.
 * @param in8  8-byte payload.
 * @param d    destination struct.
 */
static inline void protocol_decode_drive(const uint8_t* in8, protocol_drive_t* d) {
    d->thrust = protocol_get_i16(&in8[0]);
    d->strafe = protocol_get_i16(&in8[2]);
    d->yaw = protocol_get_i16(&in8[4]);
    d->gimbal = protocol_get_i16(&in8[6]);
}

// ─── TELEMETRY payload ───

/**
 * @brief Encode a TELEMETRY payload: u16 voltage_mv, i16 current_ma,
 *        u8 flags.
 * @param t     values to encode.
 * @param out5  5-byte destination.
 */
static inline void protocol_encode_telemetry(const protocol_telemetry_t* t, uint8_t* out5) {
    protocol_put_u16(&out5[0], t->voltage_mv);
    protocol_put_i16(&out5[2], t->current_ma);
    out5[4] = t->flags;
}

/**
 * @brief Decode a TELEMETRY payload.
 * @param in5  5-byte payload.
 * @param t    destination struct.
 */
static inline void protocol_decode_telemetry(const uint8_t* in5, protocol_telemetry_t* t) {
    t->voltage_mv = protocol_get_u16(&in5[0]);
    t->current_ma = protocol_get_i16(&in5[2]);
    t->flags = in5[4];
}

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif // PROTOCOL_H
