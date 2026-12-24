/*
 * Tests for the fall detector with synthetic |a| sequences, one sample per 10 ms.
 */
#include "unity.h"

#include "fall_detect.h"

#define THR_MG 2500U
#define REST_MG 1000U
#define FALLING_MG 100U
#define SAMPLES(ms) ((ms) / 10U)

static fall_detect_t s_fd;

void setUp(void)
{
    s_fd = (fall_detect_t){0};
}

void tearDown(void)
{
}

/* Alternates between base - swing and base + swing; returns the number of reported falls. */
static uint32_t feed(uint32_t base_mg, uint32_t swing_mg, uint32_t ms)
{
    uint32_t falls = 0U;

    for (uint32_t i = 0U; i < SAMPLES(ms); i++) {
        const uint32_t mag = ((i % 2U) == 0U) ? (base_mg - swing_mg) : (base_mg + swing_mg);
        falls += fall_detect_update(&s_fd, mag, THR_MG) ? 1U : 0U;
    }
    return falls;
}

/* A fall up to and including a 30 ms impact. */
static void drop(uint32_t free_fall_ms, uint32_t impact_mg)
{
    TEST_ASSERT_EQUAL_UINT32(0U, feed(REST_MG, 20U, 1000U));
    TEST_ASSERT_EQUAL_UINT32(0U, feed(FALLING_MG, 0U, free_fall_ms));
    TEST_ASSERT_EQUAL_UINT32(0U, feed(impact_mg, 0U, 30U));
}

static void test_fall_is_reported_once_with_its_peak(void)
{
    drop(150U, 4000U);
    TEST_ASSERT_EQUAL_UINT32(0U, feed(REST_MG, 20U, 1400U)); /* not before it is confirmed */
    TEST_ASSERT_EQUAL_UINT32(1U, feed(REST_MG, 20U, 3000U));
    TEST_ASSERT_EQUAL_UINT32(4000U, s_fd.peak_mg);
}

static void test_second_fall_is_reported_too(void)
{
    drop(300U, 4000U);
    TEST_ASSERT_EQUAL_UINT32(1U, feed(REST_MG, 0U, 2000U));
    drop(300U, 3000U);
    TEST_ASSERT_EQUAL_UINT32(1U, feed(REST_MG, 0U, 2000U));
    TEST_ASSERT_EQUAL_UINT32(3000U, s_fd.peak_mg);
}

static void test_getting_up_after_the_impact_is_not_a_fall(void)
{
    drop(300U, 4000U);
    TEST_ASSERT_EQUAL_UINT32(0U, feed(REST_MG, 300U, 3000U));
}

static void test_bouncing_right_after_the_impact_is_allowed(void)
{
    drop(300U, 4000U);
    TEST_ASSERT_EQUAL_UINT32(0U, feed(REST_MG, 500U, 400U));
    TEST_ASSERT_EQUAL_UINT32(1U, feed(REST_MG, 20U, 2000U));
}

static void test_impact_without_free_fall_is_ignored(void)
{
    drop(0U, 6000U);
    TEST_ASSERT_EQUAL_UINT32(0U, feed(REST_MG, 0U, 3000U));
}

static void test_walking_is_ignored(void)
{
    TEST_ASSERT_EQUAL_UINT32(0U, feed(REST_MG, 500U, 10000U));
}

static void test_free_fall_duration_boundary(void)
{
    drop(70U, 4000U);
    TEST_ASSERT_EQUAL_UINT32(0U, feed(REST_MG, 0U, 2000U));
    drop(80U, 4000U);
    TEST_ASSERT_EQUAL_UINT32(1U, feed(REST_MG, 0U, 2000U));
}

static void test_impact_threshold_boundary(void)
{
    drop(300U, THR_MG);
    TEST_ASSERT_EQUAL_UINT32(0U, feed(REST_MG, 0U, 2000U));
    drop(300U, THR_MG + 1U);
    TEST_ASSERT_EQUAL_UINT32(1U, feed(REST_MG, 0U, 2000U));
}

static void test_impact_window_boundary(void)
{
    TEST_ASSERT_EQUAL_UINT32(0U, feed(FALLING_MG, 0U, 300U));
    TEST_ASSERT_EQUAL_UINT32(0U, feed(REST_MG, 0U, 490U));
    TEST_ASSERT_EQUAL_UINT32(0U, feed(4000U, 0U, 30U));
    TEST_ASSERT_EQUAL_UINT32(1U, feed(REST_MG, 0U, 2000U));

    TEST_ASSERT_EQUAL_UINT32(0U, feed(FALLING_MG, 0U, 300U));
    TEST_ASSERT_EQUAL_UINT32(0U, feed(REST_MG, 0U, 500U));
    TEST_ASSERT_EQUAL_UINT32(0U, feed(4000U, 0U, 30U));
    TEST_ASSERT_EQUAL_UINT32(0U, feed(REST_MG, 0U, 2000U));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_fall_is_reported_once_with_its_peak);
    RUN_TEST(test_second_fall_is_reported_too);
    RUN_TEST(test_getting_up_after_the_impact_is_not_a_fall);
    RUN_TEST(test_bouncing_right_after_the_impact_is_allowed);
    RUN_TEST(test_impact_without_free_fall_is_ignored);
    RUN_TEST(test_walking_is_ignored);
    RUN_TEST(test_free_fall_duration_boundary);
    RUN_TEST(test_impact_threshold_boundary);
    RUN_TEST(test_impact_window_boundary);
    return UNITY_END();
}
