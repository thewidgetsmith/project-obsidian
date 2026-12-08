/**
 * @file test_protocol.cpp
 * @brief Tests for the shared UART wire protocol (design D2, spec
 *        uart-protocol). The header is header-only, so no HAL mock is needed.
 */

#include <string.h>
#include <unity.h>

#include "protocol.h"

// Defined in test_protocol_c.c, compiled as C.
extern "C" int protocol_c_check(void);

// ─── CRC-8 ───

void test_protocol_crc8_check_value() {
    TEST_ASSERT_EQUAL_UINT8(0xF4, protocol_crc8((const uint8_t*)"123456789", 9));
}

// ─── Frame building and parsing ───

static void round_trip(uint8_t cmd, const uint8_t* payload, uint8_t len) {
    uint8_t frame[PROTOCOL_MAX_FRAME];
    const size_t wire = protocol_build_frame(cmd, payload, len, frame, sizeof(frame));
    TEST_ASSERT_EQUAL_UINT(static_cast<int>(PROTOCOL_FRAME_OVERHEAD + len), static_cast<int>(wire));

    protocol_parser_t parser;
    protocol_parser_init(&parser);
    protocol_parse_result_t result = PROTOCOL_PARSE_IN_PROGRESS;
    for (size_t i = 0; i < wire; i++) {
        result = protocol_parse_byte(&parser, frame[i]);
    }
    TEST_ASSERT_EQUAL_INT(PROTOCOL_PARSE_FRAME_READY, result);
    TEST_ASSERT_EQUAL_UINT8(cmd, protocol_frame_cmd(&parser));
    TEST_ASSERT_EQUAL_UINT8(len, protocol_frame_len(&parser));
    if (len > 0) {
        TEST_ASSERT_EQUAL_UINT8_ARRAY(payload, protocol_frame_payload(&parser), len);
    }
}

void test_protocol_round_trip_len0() {
    round_trip(PROTOCOL_CMD_STOP, NULL, 0);
}

void test_protocol_round_trip_len8() {
    static const uint8_t payload[8] = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88};
    round_trip(PROTOCOL_CMD_DRIVE, payload, 8);
}

void test_protocol_round_trip_len16() {
    uint8_t payload[16];
    for (uint8_t i = 0; i < 16; i++) {
        payload[i] = (uint8_t)(i * 7U + 1U);
    }
    round_trip(PROTOCOL_CMD_TELEMETRY, payload, 16);
}

void test_protocol_build_rejects_len17() {
    uint8_t payload[17];
    memset(payload, 0xAB, sizeof(payload));
    uint8_t out[PROTOCOL_MAX_FRAME + 1];
    TEST_ASSERT_EQUAL_UINT(0, static_cast<int>(protocol_build_frame(PROTOCOL_CMD_DRIVE, payload, 17,
                                                                    out, sizeof(out))));
}

void test_protocol_build_rejects_short_buffer() {
    static const uint8_t payload[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    uint8_t out[PROTOCOL_FRAME_OVERHEAD + 8 - 1]; /* one byte too small */
    TEST_ASSERT_EQUAL_UINT(0, static_cast<int>(protocol_build_frame(PROTOCOL_CMD_DRIVE, payload, 8,
                                                                    out, sizeof(out))));
}

// ─── Parser recovery ───

void test_protocol_bad_crc_rejected() {
    uint8_t frame[PROTOCOL_MAX_FRAME];
    static const uint8_t payload[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    const size_t wire = protocol_build_frame(PROTOCOL_CMD_DRIVE, payload, 8, frame, sizeof(frame));
    frame[wire - 2] ^= 0x01; /* flip one CRC bit */

    protocol_parser_t parser;
    protocol_parser_init(&parser);
    protocol_parse_result_t result = PROTOCOL_PARSE_IN_PROGRESS;
    for (size_t i = 0; i < wire; i++) {
        result = protocol_parse_byte(&parser, frame[i]);
    }
    TEST_ASSERT_EQUAL_INT(PROTOCOL_PARSE_ERROR, result);
    TEST_ASSERT_EQUAL_INT(PROTOCOL_STATE_WAIT_START, (int)parser.state);

    /* The next valid frame parses normally. */
    round_trip(PROTOCOL_CMD_STOP, NULL, 0);
}

void test_protocol_bad_end_rejected() {
    uint8_t frame[PROTOCOL_MAX_FRAME];
    static const uint8_t payload[2] = {0x01, 0x02};
    const size_t wire = protocol_build_frame(PROTOCOL_CMD_HELLO, payload, 2, frame, sizeof(frame));
    frame[wire - 1] = 0x00; /* wrong END */

    protocol_parser_t parser;
    protocol_parser_init(&parser);
    protocol_parse_result_t result = PROTOCOL_PARSE_IN_PROGRESS;
    for (size_t i = 0; i < wire; i++) {
        result = protocol_parse_byte(&parser, frame[i]);
    }
    TEST_ASSERT_EQUAL_INT(PROTOCOL_PARSE_ERROR, result);
    TEST_ASSERT_EQUAL_INT(PROTOCOL_STATE_WAIT_START, (int)parser.state);
}

void test_protocol_len_over_max_resyncs() {
    protocol_parser_t parser;
    protocol_parser_init(&parser);
    TEST_ASSERT_EQUAL_INT(PROTOCOL_PARSE_IGNORE, protocol_parse_byte(&parser, PROTOCOL_START));
    TEST_ASSERT_EQUAL_INT(PROTOCOL_PARSE_ERROR, protocol_parse_byte(&parser, 17));
    TEST_ASSERT_EQUAL_INT(PROTOCOL_STATE_WAIT_START, (int)parser.state);
    TEST_ASSERT_FALSE(protocol_parser_busy(&parser));

    /* Resynchronises on the next START. */
    round_trip(PROTOCOL_CMD_STOP, NULL, 0);
}

void test_protocol_timeout_discards_partial() {
    uint8_t frame[PROTOCOL_MAX_FRAME];
    static const uint8_t payload[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    const size_t wire = protocol_build_frame(PROTOCOL_CMD_DRIVE, payload, 8, frame, sizeof(frame));

    protocol_parser_t parser;
    protocol_parser_init(&parser);
    TEST_ASSERT_EQUAL_INT(PROTOCOL_PARSE_IGNORE,
                          protocol_parse_byte(&parser, frame[0])); /* START */
    TEST_ASSERT_EQUAL_INT(PROTOCOL_PARSE_IN_PROGRESS,
                          protocol_parse_byte(&parser, frame[1])); /* LEN 8 */
    TEST_ASSERT_EQUAL_INT(PROTOCOL_PARSE_IN_PROGRESS,
                          protocol_parse_byte(&parser, frame[2])); /* CMD */
    for (uint8_t i = 0; i < 3; i++) {                              /* 3 payload bytes */
        TEST_ASSERT_EQUAL_INT(PROTOCOL_PARSE_IN_PROGRESS,
                              protocol_parse_byte(&parser, frame[3 + i]));
    }
    TEST_ASSERT_TRUE(protocol_parser_busy(&parser));
    protocol_parser_timeout(&parser);
    TEST_ASSERT_FALSE(protocol_parser_busy(&parser));

    /* A full valid frame parses after the timeout. */
    protocol_parse_result_t result = PROTOCOL_PARSE_IN_PROGRESS;
    for (size_t i = 0; i < wire; i++) {
        result = protocol_parse_byte(&parser, frame[i]);
    }
    TEST_ASSERT_EQUAL_INT(PROTOCOL_PARSE_FRAME_READY, result);
    TEST_ASSERT_EQUAL_UINT8(PROTOCOL_CMD_DRIVE, protocol_frame_cmd(&parser));
}

void test_protocol_resync_after_garbage() {
    uint8_t frame[PROTOCOL_MAX_FRAME];
    static const uint8_t payload[5] = {0x18, 0x2E, 0x24, 0xFA, 0x03};
    const size_t wire =
        protocol_build_frame(PROTOCOL_CMD_TELEMETRY, payload, 5, frame, sizeof(frame));

    protocol_parser_t parser;
    protocol_parser_init(&parser);
    static const uint8_t garbage[] = {0x00, 0xFF, 0x55, 0xAA, 0x13, 0x37};
    for (size_t i = 0; i < sizeof(garbage); i++) {
        TEST_ASSERT_EQUAL_INT(PROTOCOL_PARSE_IGNORE, protocol_parse_byte(&parser, garbage[i]));
    }
    protocol_parse_result_t result = PROTOCOL_PARSE_IN_PROGRESS;
    for (size_t i = 0; i < wire; i++) {
        result = protocol_parse_byte(&parser, frame[i]);
    }
    TEST_ASSERT_EQUAL_INT(PROTOCOL_PARSE_FRAME_READY, result);
    TEST_ASSERT_EQUAL_UINT8(PROTOCOL_CMD_TELEMETRY, protocol_frame_cmd(&parser));
    TEST_ASSERT_EQUAL_UINT8_ARRAY(payload, protocol_frame_payload(&parser), 5);
}

// ─── Payload layouts ───

void test_protocol_i16_little_endian() {
    uint8_t buf[2];
    protocol_put_i16(buf, -2);
    static const uint8_t expected[2] = {0xFE, 0xFF};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, buf, 2);
    TEST_ASSERT_EQUAL_INT(-2, protocol_get_i16(buf));
}

void test_protocol_drive_layout() {
    const protocol_drive_t d = {1000, -1000, 0, 1};
    uint8_t out8[8];
    protocol_encode_drive(&d, out8);
    static const uint8_t expected[8] = {0xE8, 0x03, 0x18, 0xFC, 0x00, 0x00, 0x01, 0x00};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, out8, 8);

    protocol_drive_t decoded;
    protocol_decode_drive(expected, &decoded);
    TEST_ASSERT_EQUAL_INT(1000, decoded.thrust);
    TEST_ASSERT_EQUAL_INT(-1000, decoded.strafe);
    TEST_ASSERT_EQUAL_INT(0, decoded.yaw);
    TEST_ASSERT_EQUAL_INT(1, decoded.gimbal);
}

void test_protocol_telemetry_layout() {
    const protocol_telemetry_t t = {11800, -1500, 0x03};
    uint8_t out5[5];
    protocol_encode_telemetry(&t, out5);
    static const uint8_t expected[5] = {0x18, 0x2E, 0x24, 0xFA, 0x03};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, out5, 5);

    protocol_telemetry_t decoded;
    protocol_decode_telemetry(expected, &decoded);
    TEST_ASSERT_EQUAL_UINT(11800, decoded.voltage_mv);
    TEST_ASSERT_EQUAL_INT(-1500, decoded.current_ma);
    TEST_ASSERT_EQUAL_UINT8(0x03, decoded.flags);
}

// ─── C compilation ───

void test_protocol_compiles_as_c() {
    TEST_ASSERT_EQUAL_INT(0xF4, protocol_c_check());
}