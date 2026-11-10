/*
 * Host compile check: every HAL header must build without ESP-IDF.
 */
#include "unity.h"

#include "hal_flash.h"
#include "hal_gpio.h"
#include "hal_i2c.h"
#include "hal_spi.h"
#include "hal_status.h"
#include "hal_time.h"
#include "hal_uart.h"

void setUp(void)
{
}

void tearDown(void)
{
}

static void test_hal_ok_is_zero(void)
{
    TEST_ASSERT_EQUAL_INT(0, HAL_OK);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_hal_ok_is_zero);
    return UNITY_END();
}
