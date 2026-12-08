/**
 * @file test_protocol_c.c
 * @brief C translation unit proving `protocol.h` compiles as C
 *        (spec uart-protocol: "Compiles as C"). No tests of its own:
 *        `test_protocol_compiles_as_c` in test_protocol.cpp calls it.
 */

#include "protocol.h"

int protocol_c_check(void) {
    return (int)protocol_crc8((const uint8_t*)"123456789", 9);
}