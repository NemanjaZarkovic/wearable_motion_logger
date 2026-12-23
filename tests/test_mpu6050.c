/*
 * Tests for the MPU6050 driver against a mock register map.
 */
#include <string.h>

#include "unity.h"

#include "mpu6050.h"

#define ADDR 0x68U
#define MAX_WRITES 8U
#define NEVER 0xFFU

static uint8_t s_regs[256];
static uint8_t s_write_order[MAX_WRITES];
static size_t s_writes;
static size_t s_reads;
static size_t s_fail_write_at;
static hal_status_t s_read_status;

static hal_status_t mock_write(uint8_t addr, uint8_t reg, const uint8_t *data, size_t len)
{
    TEST_ASSERT_EQUAL_HEX8(ADDR, addr);
    TEST_ASSERT_EQUAL_size_t(1U, len);
    TEST_ASSERT_LESS_THAN_size_t(MAX_WRITES, s_writes);
    if (s_writes == s_fail_write_at) {
        return HAL_ERR_IO;
    }
    s_write_order[s_writes] = reg;
    s_writes++;
    s_regs[reg] = data[0];
    return HAL_OK;
}

static hal_status_t mock_read(uint8_t addr, uint8_t reg, uint8_t *data, size_t len)
{
    TEST_ASSERT_EQUAL_HEX8(ADDR, addr);
    s_reads++;
    if (s_read_status == HAL_OK) {
        memcpy(data, &s_regs[reg], len);
    }
    return s_read_status;
}

static const hal_i2c_t s_i2c = {.write_reg = mock_write, .read_reg = mock_read};

void setUp(void)
{
    memset(s_regs, 0, sizeof(s_regs));
    s_regs[0x75] = 0x68U; /* WHO_AM_I */
    s_regs[0x6B] = 0x40U; /* PWR_MGMT_1 reset value: sleep */
    s_writes = 0U;
    s_reads = 0U;
    s_fail_write_at = NEVER;
    s_read_status = HAL_OK;
}

void tearDown(void)
{
}

static void test_init_wakes_and_configures(void)
{
    TEST_ASSERT_EQUAL_INT(MPU6050_OK, mpu6050_init(&s_i2c));
    TEST_ASSERT_EQUAL_HEX8(0x6BU, s_write_order[0]); /* wake before configuring */
    TEST_ASSERT_EQUAL_HEX8(0x01U, s_regs[0x6B]);
    TEST_ASSERT_EQUAL_HEX8(0x03U, s_regs[0x1A]);
    TEST_ASSERT_EQUAL_HEX8(0x09U, s_regs[0x19]);
    TEST_ASSERT_EQUAL_HEX8(0x18U, s_regs[0x1C]);
}

static void test_init_rejects_wrong_id(void)
{
    s_regs[0x75] = 0x70U;
    TEST_ASSERT_EQUAL_INT(MPU6050_ERR_ID, mpu6050_init(&s_i2c));
    TEST_ASSERT_EQUAL_size_t(0U, s_writes);
}

static void test_init_reports_bus_errors(void)
{
    s_fail_write_at = 2U;
    TEST_ASSERT_EQUAL_INT(MPU6050_ERR_BUS, mpu6050_init(&s_i2c));
    s_read_status = HAL_ERR_TIMEOUT;
    TEST_ASSERT_EQUAL_INT(MPU6050_ERR_BUS, mpu6050_init(&s_i2c));
}

static void test_read_scales_a_big_endian_frame(void)
{
    static const uint8_t frame[] = {
        0x08, 0x00, /* ax  2048 ->  1 g */
        0xFC, 0x00, /* ay -1024 -> -0.5 g */
        0x80, 0x00, /* az -32768 -> -16 g */
        0xF0, 0xE4, /* temp -3868 -> 25.154 C */
        0x00, 0x83, /* gx  131 -> 1 deg/s */
        0xFF, 0x7D, /* gy -131 -> -1 deg/s */
        0x7F, 0xFF, /* gz 32767 -> 250.129 deg/s */
    };
    mpu6050_sample_t s;

    memcpy(&s_regs[0x3B], frame, sizeof(frame));
    TEST_ASSERT_EQUAL_INT(MPU6050_OK, mpu6050_read(&s_i2c, &s));
    TEST_ASSERT_EQUAL_size_t(1U, s_reads); /* one burst */
    TEST_ASSERT_EQUAL_INT32(1000, s.accel_mg[0]);
    TEST_ASSERT_EQUAL_INT32(-500, s.accel_mg[1]);
    TEST_ASSERT_EQUAL_INT32(-16000, s.accel_mg[2]);
    TEST_ASSERT_EQUAL_INT32(25154, s.temp_mc);
    TEST_ASSERT_EQUAL_INT32(1000, s.gyro_mdps[0]);
    TEST_ASSERT_EQUAL_INT32(-1000, s.gyro_mdps[1]);
    TEST_ASSERT_EQUAL_INT32(250129, s.gyro_mdps[2]);
}

static void test_read_error_leaves_the_sample_untouched(void)
{
    mpu6050_sample_t s = {.temp_mc = 42};

    s_read_status = HAL_ERR_TIMEOUT;
    TEST_ASSERT_EQUAL_INT(MPU6050_ERR_BUS, mpu6050_read(&s_i2c, &s));
    TEST_ASSERT_EQUAL_INT32(42, s.temp_mc);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_init_wakes_and_configures);
    RUN_TEST(test_init_rejects_wrong_id);
    RUN_TEST(test_init_reports_bus_errors);
    RUN_TEST(test_read_scales_a_big_endian_frame);
    RUN_TEST(test_read_error_leaves_the_sample_untouched);
    return UNITY_END();
}
