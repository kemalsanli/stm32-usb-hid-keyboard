#include "test_framework.h"

static void test_arithmetic(void) {
    EXPECT_EQ_INT(2 + 2, 4, "basic addition");
    EXPECT(1 < 2, "ordering");
    EXPECT_STR_EQ("abc", "abc", "string equality");
}

TEST_MAIN_BEGIN() {
    RUN_TEST(test_arithmetic);
    TEST_MAIN_END();
}
