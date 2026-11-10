/*
 * port_esp32 entry point: one-time bus initialisation and the ESP-IDF error mapping.
 */
#include <stdbool.h>

#include "port_esp32.h"
#include "port_esp32_priv.h"

static bool s_initialised = false;

hal_status_t port_map_err(esp_err_t err)
{
    hal_status_t status;

    if (err == ESP_OK) {
        status = HAL_OK;
    } else if (err == ESP_ERR_TIMEOUT) {
        status = HAL_ERR_TIMEOUT;
    } else if (err == ESP_ERR_INVALID_ARG) {
        status = HAL_ERR_PARAM;
    } else {
        status = HAL_ERR_IO;
    }
    return status;
}

hal_status_t port_esp32_init(void)
{
    hal_status_t status;

    if (s_initialised) {
        return HAL_ERR_BUSY;
    }
    /* Set before the steps run: a partial init is not retried, the buses would be busy. */
    s_initialised = true;

    status = port_gpio_init();
    if (status == HAL_OK) {
        status = port_i2c_init();
    }
    if (status == HAL_OK) {
        status = port_spi_init();
    }
    if (status == HAL_OK) {
        status = port_uart_init();
    }
    if (status == HAL_OK) {
        /* A missing partition is not an init error: port_esp32_flash() returns NULL. */
        port_flash_init();
    }
    return status;
}
