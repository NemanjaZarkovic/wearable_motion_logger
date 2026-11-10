/*
 * ESP32 implementation of the HAL interfaces (ESP-IDF v5.3+).
 * Only HAL headers are included here, so callers stay free of ESP-IDF types.
 */
#ifndef PORT_ESP32_H
#define PORT_ESP32_H

#include "hal_flash.h"
#include "hal_gpio.h"
#include "hal_i2c.h"
#include "hal_spi.h"
#include "hal_status.h"
#include "hal_time.h"
#include "hal_uart.h"

/*
 * Initialise the GPIO ISR service, I2C (SDA 21, SCL 22, 400 kHz), SPI (VSPI, MOSI 23, SCLK 18,
 * CS 5, 20 MHz), UART0 (115200) and look up the "evlog" partition.
 * Returns the first failing status. Call once: any further call returns HAL_ERR_BUSY.
 */
hal_status_t port_esp32_init(void);

const hal_gpio_t *port_esp32_gpio(void);
const hal_i2c_t *port_esp32_i2c(void);
const hal_spi_t *port_esp32_spi(void);
const hal_uart_t *port_esp32_uart(void);
const hal_time_t *port_esp32_time(void);
const hal_flash_t *port_esp32_flash(void); /* NULL if partition "evlog" is missing */

#endif /* PORT_ESP32_H */
