/*
 * Common status codes returned by every HAL function.
 * ESP-IDF mapping (port_esp32): ESP_ERR_TIMEOUT -> HAL_ERR_TIMEOUT,
 * ESP_ERR_INVALID_ARG -> HAL_ERR_PARAM, any other error -> HAL_ERR_IO.
 */
#ifndef HAL_STATUS_H
#define HAL_STATUS_H

typedef enum {
    HAL_OK = 0,
    HAL_ERR_PARAM,
    HAL_ERR_TIMEOUT,
    HAL_ERR_NACK,
    HAL_ERR_BUSY,
    HAL_ERR_IO
} hal_status_t;

#endif /* HAL_STATUS_H */
