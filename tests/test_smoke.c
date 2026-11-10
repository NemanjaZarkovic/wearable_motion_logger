#include "unity.h"

void setUp(void)
{
}

void tearDown(void)
{
}

static void test_unity_runs(void)
{
    TEST_ASSERT_EQUAL_UINT32(4u, 2u + 2u);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_unity_runs);
    return UNITY_END();
}
