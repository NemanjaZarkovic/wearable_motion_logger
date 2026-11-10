/*
 * Private to the port_esp32 component: pin map, bus settings and per-module init.
 * Pin map: docs/HARDWARE.md.
 */
#ifndef PORT_ESP32_PRIV_H
#define PORT_ESP32_PRIV_H

#include "esp_err.h"

#include "hal_status.h"

/* I2C bus (MPU6050) */
#define PORT_I2C_SDA_PIN 21
#define PORT_I2C_SCL_PIN 22
#define PORT_I2C_SPEED_HZ 400000U

/* SPI bus (ILI9341), VSPI native IO_MUX pins */
#define PORT_SPI_MOSI_PIN 23
#define PORT_SPI_SCLK_PIN 18
#define PORT_SPI_MISO_PIN (-1) /* display is write-only */
#define PORT_SPI_CS_PIN 5
#define PORT_SPI_CLOCK_HZ 20000000

/* UART0 (shared with the ESP-IDF console) */
#define PORT_UART_BAUD 115200
#define PORT_UART_RX_BUF_SIZE 256 /* must exceed the 128-byte hardware FIFO */

/* Maps an ESP-IDF error to the HAL status (see hal_status.h). */
hal_status_t port_map_err(esp_err_t err);

hal_status_t port_gpio_init(void);
hal_status_t port_i2c_init(void);
hal_status_t port_spi_init(void);
hal_status_t port_uart_init(void);
void port_flash_init(void);

#endif /* PORT_ESP32_PRIV_H */
