/*
 * SPI master interface (transmit only).
 * CS is handled by the SPI peripheral, D/C by hal_gpio in the display driver.
 */
#ifndef HAL_SPI_H
#define HAL_SPI_H

#include <stddef.h>
#include <stdint.h>

#include "hal_status.h"

typedef struct {
    hal_status_t (*transmit)(const uint8_t *data, size_t len);
} hal_spi_t;

#endif /* HAL_SPI_H */
