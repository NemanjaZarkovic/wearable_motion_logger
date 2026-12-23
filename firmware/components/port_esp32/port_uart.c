/*
 * hal_uart on the ESP-IDF UART driver (driver/uart.h), UART0 at 115200 8N1.
 * UART0 is also the ESP-IDF console: printf is routed through the same driver.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "driver/uart.h"
#include "driver/uart_vfs.h"
#include "freertos/FreeRTOS.h"

#include "port_esp32.h"
#include "port_esp32_priv.h"

#define PORT_UART_NUM UART_NUM_0
#define PORT_UART_TX_BUF_SIZE 0 /* 0: uart_write_bytes() blocks until data is in the FIFO */
#define PORT_UART_QUEUE_SIZE 0  /* no event queue */
#define PORT_UART_INTR_FLAGS 0
#define PORT_UART_MAX_LEN 0x7FFFFFFFU /* driver returns int byte counts */

/* Rounds up, so a short timeout never becomes a non-blocking read. UINT32_MAX waits forever. */
static TickType_t ms_to_ticks(uint32_t ms)
{
    TickType_t ticks = portMAX_DELAY;

    if (ms != UINT32_MAX) {
        ticks = ms / portTICK_PERIOD_MS;
        if ((ms % portTICK_PERIOD_MS) != 0U) {
            ticks++;
        }
    }
    return ticks;
}

static hal_status_t uart_port_write(const uint8_t *data, size_t len)
{
    if ((data == NULL) || (len == 0U) || (len > PORT_UART_MAX_LEN)) {
        return HAL_ERR_PARAM;
    }
    const int written = uart_write_bytes(PORT_UART_NUM, data, len);
    return (written == (int)len) ? HAL_OK : HAL_ERR_IO;
}

static size_t uart_port_read(uint8_t *data, size_t max_len, uint32_t timeout_ms)
{
    if ((data == NULL) || (max_len == 0U)) {
        return 0U;
    }
    const size_t want = (max_len > PORT_UART_MAX_LEN) ? PORT_UART_MAX_LEN : max_len;
    const int got = uart_read_bytes(PORT_UART_NUM, data, (uint32_t)want, ms_to_ticks(timeout_ms));
    return (got > 0) ? (size_t)got : 0U; /* -1 (error) reads as nothing received */
}

static const hal_uart_t s_uart = {
    .write = uart_port_write,
    .read = uart_port_read,
};

hal_status_t port_uart_init(void)
{
    const uart_config_t cfg = {
        .baud_rate = PORT_UART_BAUD,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    /* uart_param_config() resets the TX FIFO and would cut off boot output still in it. */
    fflush(stdout);
    esp_err_t err = uart_wait_tx_idle_polling(PORT_UART_NUM);
    if (err == ESP_OK) {
        err = uart_param_config(PORT_UART_NUM, &cfg);
    }
    if (err == ESP_OK) {
        err = uart_driver_install(PORT_UART_NUM, PORT_UART_RX_BUF_SIZE, PORT_UART_TX_BUF_SIZE,
                                  PORT_UART_QUEUE_SIZE, NULL, PORT_UART_INTR_FLAGS);
    }
    if (err == ESP_OK) {
        uart_vfs_dev_use_driver(PORT_UART_NUM);
    }
    return port_map_err(err);
}

const hal_uart_t *port_esp32_uart(void)
{
    return &s_uart;
}
