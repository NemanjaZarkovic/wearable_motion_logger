#ifndef MPU6050_H
#define MPU6050_H

/*
 * MPU6050 accelerometer and gyroscope over hal_i2c, polled.
 * Registers: InvenSense "MPU-6000/MPU-6050 Register Map and Descriptions" (RM-MPU-6000A).
 */

#include <stdint.h>

#include "hal_i2c.h"

typedef enum {
    MPU6050_OK = 0,
    MPU6050_ERR_BUS, /* I2C transfer failed */
    MPU6050_ERR_ID   /* WHO_AM_I does not match */
} mpu6050_status_t;

typedef struct {
    int32_t accel_mg[3];  /* x, y, z; +-16 g */
    int32_t gyro_mdps[3]; /* x, y, z; +-250 deg/s */
    int32_t temp_mc;      /* 1/1000 degree Celsius */
} mpu6050_sample_t;

/**
 * Check the device ID, wake the sensor and configure it for 100 Hz sampling.
 * Safe to call again to recover a sensor that was reset or reconnected.
 * @param i2c bus the sensor is on
 * @return MPU6050_OK, or the first error
 */
mpu6050_status_t mpu6050_init(const hal_i2c_t *i2c);

/**
 * Read one sample in a single burst, so all axes belong to the same instant.
 * @param i2c bus the sensor is on
 * @param out sample; left untouched on error
 * @return MPU6050_OK or MPU6050_ERR_BUS
 */
mpu6050_status_t mpu6050_read(const hal_i2c_t *i2c, mpu6050_sample_t *out);

#endif /* MPU6050_H */
