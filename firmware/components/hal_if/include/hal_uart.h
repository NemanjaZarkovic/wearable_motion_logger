/* UART interface: blocking write, read with timeout. */
#ifndef HAL_UART_H
#define HAL_UART_H

#include <stddef.h>
#include <stdint.h>

#include "hal_status.h"

typedef struct {
    hal_status_t (*write)(const uint8_t *data, size_t len);
    size_t (*read)(uint8_t *data, size_t max_len,
                   uint32_t timeout_ms); /* returns bytes read; UINT32_MAX ms waits forever */
} hal_uart_t;

#endif /* HAL_UART_H */
