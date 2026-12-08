#include <unity.h>

void setUp() {}
void tearDown() {}

void test_placeholder_skeleton();

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_placeholder_skeleton);
    return UNITY_END();
}