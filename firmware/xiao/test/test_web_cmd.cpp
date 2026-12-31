/**
 * @file test_web_cmd.cpp
 * @brief Tests for the web control command parser (design D2, task 1.1).
 */
#include <cstring>

#include "unity.h"
#include "web_cmd.h"

// ─── Helpers ───

/**
 * @brief Parse a NUL-terminated command string.
 * @param s Command text.
 * @param out Destination command.
 * @return The parse result.
 */
static web_cmd_result_t parse(const char* s, web_cmd_t* out) {
    return web_cmd_parse(s, strlen(s), out);
}

// ─── Tests ───

void test_web_cmd_parse_drive() {
    web_cmd_t cmd;
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_OK, parse("D 500 0 -200 0", &cmd));
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_DRIVE, static_cast<uint8_t>(cmd.id));
    TEST_ASSERT_EQUAL_UINT8(4, cmd.argc);
    TEST_ASSERT_EQUAL_INT32(500, cmd.args[0]);
    TEST_ASSERT_EQUAL_INT32(0, cmd.args[1]);
    TEST_ASSERT_EQUAL_INT32(-200, cmd.args[2]);
    TEST_ASSERT_EQUAL_INT32(0, cmd.args[3]);
}

void test_web_cmd_parse_stop() {
    web_cmd_t cmd;
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_OK, parse("S", &cmd));
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_STOP, static_cast<uint8_t>(cmd.id));
    TEST_ASSERT_EQUAL_UINT8(0, cmd.argc);
}

void test_web_cmd_extra_spaces_and_newline() {
    web_cmd_t cmd;
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_OK, parse("  D  1  2  3  4 \n", &cmd));
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_DRIVE, static_cast<uint8_t>(cmd.id));
    TEST_ASSERT_EQUAL_UINT8(4, cmd.argc);
    TEST_ASSERT_EQUAL_INT32(1, cmd.args[0]);
    TEST_ASSERT_EQUAL_INT32(2, cmd.args[1]);
    TEST_ASSERT_EQUAL_INT32(3, cmd.args[2]);
    TEST_ASSERT_EQUAL_INT32(4, cmd.args[3]);
}

void test_web_cmd_unknown_verb() {
    web_cmd_t cmd;
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_UNKNOWN, parse("L 1", &cmd));
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_UNKNOWN, parse("LIGHT 1", &cmd));
    // A 9-letter verb such as "HEADLIGHT" is BAD: verbs are at most 8 letters.
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_BAD, parse("HEADLIGHT 1", &cmd));
}

void test_web_cmd_wrong_arg_count() {
    web_cmd_t cmd;
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_BAD, parse("D 500 0 -200", &cmd));
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_BAD, parse("S 1", &cmd));
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_BAD, parse("D 1 2 3 4 5", &cmd));
}

void test_web_cmd_out_of_range() {
    web_cmd_t cmd;
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_BAD, parse("D 1001 0 0 0", &cmd));
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_BAD, parse("D 0 0 0 -1001", &cmd));
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_OK, parse("D 1000 -1000 0 0", &cmd));
}

void test_web_cmd_bad_number() {
    web_cmd_t cmd;
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_BAD, parse("D 5 x 0 0", &cmd));
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_BAD, parse("D +5 0 0 0", &cmd));
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_BAD, parse("D 1234567 0 0 0", &cmd));
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_BAD, parse("D - 0 0 0", &cmd));
}

void test_web_cmd_lowercase_verb() {
    web_cmd_t cmd;
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_BAD, parse("d 1 2 3 4", &cmd));
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_BAD, parse("TOOLONGVERB", &cmd));
}

void test_web_cmd_empty_and_too_long() {
    web_cmd_t cmd;
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_BAD, parse("", &cmd));
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_BAD, parse("   ", &cmd));

    char long_frame[CONFIG_WEB_CMD_MAX_LEN + 1];
    memset(long_frame, 'S', sizeof(long_frame));
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_BAD, web_cmd_parse(long_frame, sizeof(long_frame), &cmd));
}

void test_web_cmd_control_char() {
    web_cmd_t cmd;
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_BAD, parse("D 1 2 3 4\t", &cmd));
    TEST_ASSERT_EQUAL_UINT8(WEB_CMD_BAD, parse("D 1\t2 3 4", &cmd));
}

void test_web_cmd_def_table() {
    const web_cmd_def_t* drive = web_cmd_def(WEB_CMD_DRIVE);
    TEST_ASSERT_NOT_NULL(drive);
    TEST_ASSERT_EQUAL_STRING("D", drive->verb);
    TEST_ASSERT_EQUAL_UINT8(4, drive->argc);
    TEST_ASSERT_EQUAL_INT32(-1000, drive->min);
    TEST_ASSERT_EQUAL_INT32(1000, drive->max);

    const web_cmd_def_t* stop = web_cmd_def(WEB_CMD_STOP);
    TEST_ASSERT_NOT_NULL(stop);
    TEST_ASSERT_EQUAL_STRING("S", stop->verb);
    TEST_ASSERT_EQUAL_UINT8(0, stop->argc);

    TEST_ASSERT_NULL(web_cmd_def(WEB_CMD_COUNT));
}
