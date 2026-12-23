#include "mpu6050.h"

#include <stddef.h>

#define MPU6050_ADDR 0x68U /* AD0 low */

#define REG_SMPLRT_DIV 0x19U
#define REG_CONFIG 0x1AU
#define REG_ACCEL_CONFIG 0x1CU
#define REG_ACCEL_XOUT_H 0x3BU /* accel, temp, gyro: 14 bytes, big-endian, up to 0x48 */
#define REG_PWR_MGMT_1 0x6BU
#define REG_WHO_AM_I 0x75U

#define WHO_AM_I_VALUE 0x68U
#define PWR_WAKE_CLK_GYRO_X 0x01U /* SLEEP = 0, clock from the X gyro PLL */
#define CONFIG_DLPF_44HZ 0x03U    /* below half the sample rate; also sets the gyro rate to 1 kHz */
#define SMPLRT_100HZ 9U           /* 1 kHz / (1 + 9) */
#define ACCEL_FS_16G 0x18U        /* AFS_SEL = 3; the impact threshold goes up to 8 g */

#define FRAME_LEN 14U
#define TEMP_OFFSET 6U
#define GYRO_OFFSET 8U
#define AXES 3U

#define MILLI 1000
#define ACCEL_LSB_PER_G 2048
#define GYRO_LSB_PER_DPS 131 /* reset default, +-250 deg/s */
#define TEMP_LSB_PER_C 340
#define TEMP_BIAS_MC 36530

typedef struct {
    uint8_t reg;
    uint8_t value;
} reg_write_t;

static int32_t be16(const uint8_t *p)
{
    return (int16_t)(uint16_t)(((uint16_t)p[0] << 8U) | p[1]);
}

mpu6050_status_t mpu6050_init(const hal_i2c_t *i2c)
{
    static const reg_write_t writes[] = {
        {REG_PWR_MGMT_1, PWR_WAKE_CLK_GYRO_X}, /* first: the sensor resets into sleep */
        {REG_CONFIG, CONFIG_DLPF_44HZ},
        {REG_SMPLRT_DIV, SMPLRT_100HZ},
        {REG_ACCEL_CONFIG, ACCEL_FS_16G},
    };
    uint8_t id = 0U;

    if (i2c->read_reg(MPU6050_ADDR, REG_WHO_AM_I, &id, sizeof(id)) != HAL_OK) {
        return MPU6050_ERR_BUS;
    }
    if (id != WHO_AM_I_VALUE) {
        return MPU6050_ERR_ID;
    }
    for (size_t i = 0U; i < (sizeof(writes) / sizeof(writes[0])); i++) {
        if (i2c->write_reg(MPU6050_ADDR, writes[i].reg, &writes[i].value, 1U) != HAL_OK) {
            return MPU6050_ERR_BUS;
        }
    }
    return MPU6050_OK;
}

mpu6050_status_t mpu6050_read(const hal_i2c_t *i2c, mpu6050_sample_t *out)
{
    uint8_t frame[FRAME_LEN];

    if (i2c->read_reg(MPU6050_ADDR, REG_ACCEL_XOUT_H, frame, sizeof(frame)) != HAL_OK) {
        return MPU6050_ERR_BUS;
    }
    for (size_t i = 0U; i < AXES; i++) {
        out->accel_mg[i] = (be16(&frame[2U * i]) * MILLI) / ACCEL_LSB_PER_G;
        out->gyro_mdps[i] = (be16(&frame[GYRO_OFFSET + (2U * i)]) * MILLI) / GYRO_LSB_PER_DPS;
    }
    out->temp_mc = ((be16(&frame[TEMP_OFFSET]) * MILLI) / TEMP_LSB_PER_C) + TEMP_BIAS_MC;
    return MPU6050_OK;
}
