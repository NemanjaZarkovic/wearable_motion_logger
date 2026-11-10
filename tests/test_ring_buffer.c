#include "ring_buffer.h"
#include "unity.h"

#include <stdint.h>

#define RB_TEST_SIZE 8u
#define RB_TEST_SIZE_ODD 6u
#define RB_TEST_SIZE_NON_POW2 12u
#define RB_TEST_WRAP_OFFSET 2u
#define RB_TEST_WRAP_COUNT 5u
#define RB_TEST_UNTOUCHED 0xA5u

static uint8_t storage[RB_TEST_SIZE];
static ring_buffer_t rb;

void setUp(void)
{
    TEST_ASSERT_EQUAL(RB_OK, ring_buffer_init(&rb, storage, RB_TEST_SIZE));
}

void tearDown(void)
{
}

static void test_init_rejects_bad_params(void)
{
    ring_buffer_t local;
    TEST_ASSERT_EQUAL(RB_ERR_PARAM, ring_buffer_init(NULL, storage, RB_TEST_SIZE));
    TEST_ASSERT_EQUAL(RB_ERR_PARAM, ring_buffer_init(&local, NULL, RB_TEST_SIZE));
    TEST_ASSERT_EQUAL(RB_ERR_PARAM, ring_buffer_init(&local, storage, 0u));
    TEST_ASSERT_EQUAL(RB_ERR_PARAM, ring_buffer_init(&local, storage, 1u));
    TEST_ASSERT_EQUAL(RB_ERR_PARAM, ring_buffer_init(&local, storage, RB_TEST_SIZE_ODD));
    TEST_ASSERT_EQUAL(RB_ERR_PARAM, ring_buffer_init(&local, storage, RB_TEST_SIZE_NON_POW2));
    TEST_ASSERT_EQUAL(RB_OK, ring_buffer_init(&local, storage, 2u));
    TEST_ASSERT_EQUAL(RB_OK, ring_buffer_init(&local, storage, RB_TEST_SIZE));
}

static void test_new_buffer_is_empty(void)
{
    uint8_t out = 0u;
    TEST_ASSERT_EQUAL_UINT32(0u, ring_buffer_count(&rb));
    TEST_ASSERT_EQUAL_UINT32(RB_TEST_SIZE, ring_buffer_free(&rb));
    TEST_ASSERT_EQUAL(RB_ERR_EMPTY, ring_buffer_pop(&rb, &out));
}

static void test_push_pop_preserves_order(void)
{
    uint8_t out = 0u;
    uint8_t i;
    for (i = 1u; i <= 3u; i++) {
        TEST_ASSERT_EQUAL(RB_OK, ring_buffer_push(&rb, i));
    }
    for (i = 1u; i <= 3u; i++) {
        TEST_ASSERT_EQUAL(RB_OK, ring_buffer_pop(&rb, &out));
        TEST_ASSERT_EQUAL_UINT8(i, out);
    }
    TEST_ASSERT_EQUAL_UINT32(0u, ring_buffer_count(&rb));
}

static void test_full_rejects_and_counts_dropped(void)
{
    uint8_t out = 0u;
    uint8_t i;
    for (i = 0u; i < RB_TEST_SIZE; i++) {
        TEST_ASSERT_EQUAL(RB_OK, ring_buffer_push(&rb, (uint8_t)(i + 10u)));
    }
    TEST_ASSERT_EQUAL(RB_ERR_FULL, ring_buffer_push(&rb, 99u));
    TEST_ASSERT_EQUAL_UINT32(1u, rb.dropped);
    TEST_ASSERT_EQUAL(RB_OK, ring_buffer_pop(&rb, &out));
    TEST_ASSERT_EQUAL_UINT8(10u, out);
}

static void test_wrap_around(void)
{
    uint8_t out = 0u;
    uint8_t i;
    for (i = 0u; i < 6u; i++) {
        TEST_ASSERT_EQUAL(RB_OK, ring_buffer_push(&rb, i));
    }
    for (i = 0u; i < 6u; i++) {
        TEST_ASSERT_EQUAL(RB_OK, ring_buffer_pop(&rb, &out));
    }
    for (i = 0u; i < RB_TEST_SIZE; i++) {
        TEST_ASSERT_EQUAL(RB_OK, ring_buffer_push(&rb, (uint8_t)(i + 100u)));
    }
    for (i = 0u; i < RB_TEST_SIZE; i++) {
        TEST_ASSERT_EQUAL(RB_OK, ring_buffer_pop(&rb, &out));
        TEST_ASSERT_EQUAL_UINT8((uint8_t)(i + 100u), out);
    }
}

static void test_pop_empty_leaves_output_untouched(void)
{
    uint8_t out = RB_TEST_UNTOUCHED;
    TEST_ASSERT_EQUAL(RB_ERR_EMPTY, ring_buffer_pop(&rb, &out));
    TEST_ASSERT_EQUAL_UINT8(RB_TEST_UNTOUCHED, out);
}

static void test_indices_wrap_past_uint32_max(void)
{
    uint8_t out = 0u;
    uint8_t i;
    rb.head = UINT32_MAX - RB_TEST_WRAP_OFFSET;
    rb.tail = UINT32_MAX - RB_TEST_WRAP_OFFSET;
    for (i = 0u; i < RB_TEST_WRAP_COUNT; i++) {
        TEST_ASSERT_EQUAL(RB_OK, ring_buffer_push(&rb, (uint8_t)(i + 1u)));
    }
    TEST_ASSERT_EQUAL_UINT32(RB_TEST_WRAP_COUNT, ring_buffer_count(&rb));
    TEST_ASSERT_EQUAL_UINT32(RB_TEST_SIZE - RB_TEST_WRAP_COUNT, ring_buffer_free(&rb));
    for (i = 0u; i < RB_TEST_WRAP_COUNT; i++) {
        TEST_ASSERT_EQUAL(RB_OK, ring_buffer_pop(&rb, &out));
        TEST_ASSERT_EQUAL_UINT8((uint8_t)(i + 1u), out);
    }
    TEST_ASSERT_EQUAL_UINT32(0u, ring_buffer_count(&rb));
}

static void test_full_and_empty_across_uint32_wrap(void)
{
    uint8_t out = 0u;
    uint8_t i;
    rb.head = UINT32_MAX - RB_TEST_WRAP_OFFSET;
    rb.tail = UINT32_MAX - RB_TEST_WRAP_OFFSET;
    for (i = 0u; i < RB_TEST_SIZE; i++) {
        TEST_ASSERT_EQUAL(RB_OK, ring_buffer_push(&rb, (uint8_t)(i + 1u)));
    }
    TEST_ASSERT_EQUAL(RB_ERR_FULL, ring_buffer_push(&rb, RB_TEST_UNTOUCHED));
    for (i = 0u; i < RB_TEST_SIZE; i++) {
        TEST_ASSERT_EQUAL(RB_OK, ring_buffer_pop(&rb, &out));
        TEST_ASSERT_EQUAL_UINT8((uint8_t)(i + 1u), out);
    }
    TEST_ASSERT_EQUAL(RB_ERR_EMPTY, ring_buffer_pop(&rb, &out));
}

static void test_null_args_on_push_pop(void)
{
    uint8_t out = 0u;
    TEST_ASSERT_EQUAL(RB_ERR_PARAM, ring_buffer_push(NULL, 1u));
    TEST_ASSERT_EQUAL(RB_ERR_PARAM, ring_buffer_pop(NULL, &out));
    TEST_ASSERT_EQUAL(RB_ERR_PARAM, ring_buffer_pop(&rb, NULL));
}

static void test_push_pop_after_failed_init_are_rejected(void)
{
    ring_buffer_t zeroed = {0};
    uint8_t out = RB_TEST_UNTOUCHED;
    uint8_t i;

    /* Zeroed struct, failed init. */
    TEST_ASSERT_EQUAL(RB_ERR_PARAM, ring_buffer_init(&zeroed, NULL, RB_TEST_SIZE));
    TEST_ASSERT_EQUAL(RB_ERR_PARAM, ring_buffer_push(&zeroed, 1u));
    TEST_ASSERT_EQUAL(RB_ERR_PARAM, ring_buffer_pop(&zeroed, &out));
    TEST_ASSERT_EQUAL_UINT8(RB_TEST_UNTOUCHED, out);
    TEST_ASSERT_EQUAL_UINT32(0u, ring_buffer_count(&zeroed));
    TEST_ASSERT_EQUAL_UINT32(0u, ring_buffer_free(&zeroed));

    /* Previously valid buffer, then failed re-init. */
    for (i = 0u; i < 3u; i++) {
        storage[i] = 0u;
        TEST_ASSERT_EQUAL(RB_OK, ring_buffer_push(&rb, (uint8_t)(i + 1u)));
    }
    TEST_ASSERT_EQUAL(RB_ERR_PARAM, ring_buffer_init(&rb, storage, RB_TEST_SIZE_ODD));
    for (i = 0u; i < RB_TEST_SIZE; i++) {
        storage[i] = RB_TEST_UNTOUCHED;
    }
    TEST_ASSERT_EQUAL(RB_ERR_PARAM, ring_buffer_push(&rb, 1u));
    TEST_ASSERT_EQUAL(RB_ERR_PARAM, ring_buffer_pop(&rb, &out));
    TEST_ASSERT_EQUAL_UINT8(RB_TEST_UNTOUCHED, out);
    TEST_ASSERT_EQUAL_UINT32(0u, ring_buffer_count(&rb));
    TEST_ASSERT_EQUAL_UINT32(0u, ring_buffer_free(&rb));
    for (i = 0u; i < RB_TEST_SIZE; i++) {
        TEST_ASSERT_EQUAL_UINT8(RB_TEST_UNTOUCHED, storage[i]);
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_init_rejects_bad_params);
    RUN_TEST(test_new_buffer_is_empty);
    RUN_TEST(test_push_pop_preserves_order);
    RUN_TEST(test_full_rejects_and_counts_dropped);
    RUN_TEST(test_wrap_around);
    RUN_TEST(test_pop_empty_leaves_output_untouched);
    RUN_TEST(test_indices_wrap_past_uint32_max);
    RUN_TEST(test_full_and_empty_across_uint32_wrap);
    RUN_TEST(test_null_args_on_push_pop);
    RUN_TEST(test_push_pop_after_failed_init_are_rejected);
    return UNITY_END();
}
