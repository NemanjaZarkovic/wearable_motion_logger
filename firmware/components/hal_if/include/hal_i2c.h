/* I2C master interface: register-oriented access to 7-bit devices. */
#ifndef HAL_I2C_H
#define HAL_I2C_H

#include <stddef.h>
#include <stdint.h>

#include "hal_status.h"

typedef struct {
    hal_status_t (*write_reg)(uint8_t dev_addr, uint8_t reg, const uint8_t *data, size_t len);
    hal_status_t (*read_reg)(uint8_t dev_addr, uint8_t reg, uint8_t *data, size_t len);
} hal_i2c_t;

#endif /* HAL_I2C_H */
