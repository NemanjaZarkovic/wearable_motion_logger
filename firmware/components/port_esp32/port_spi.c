/*
 * hal_spi on the ESP-IDF SPI master driver (driver/spi_master.h).
 * SPI3_HOST (VSPI), mode 0, hardware CS. Transfers are blocking (polling).
 */
#include <stddef.h>
#include <stdint.h>

#include "driver/spi_master.h"

#include "port_esp32.h"
#include "port_esp32_priv.h"

#define PORT_SPI_HOST SPI3_HOST
#define PORT_SPI_MODE 0U
#define PORT_SPI_QUEUE_SIZE 1
#define PORT_SPI_PIN_UNUSED (-1)
#define PORT_SPI_MAX_TRANSFER 4096U /* bytes per transmit() call */
#define PORT_SPI_BITS_PER_BYTE 8U

static spi_device_handle_t s_dev = NULL;

static hal_status_t spi_port_transmit(const uint8_t *data, size_t len)
{
    if ((s_dev == NULL) || (data == NULL) || (len == 0U) || (len > PORT_SPI_MAX_TRANSFER)) {
        return HAL_ERR_PARAM;
    }
    /* A non-DMA-capable buffer (e.g. const data in flash) is bounced by the driver. */
    spi_transaction_t trans = {
        .length = len * PORT_SPI_BITS_PER_BYTE,
        .tx_buffer = data,
        .rx_buffer = NULL,
    };
    return port_map_err(spi_device_polling_transmit(s_dev, &trans));
}

static const hal_spi_t s_spi = {
    .transmit = spi_port_transmit,
};

hal_status_t port_spi_init(void)
{
    const spi_bus_config_t bus_cfg = {
        .mosi_io_num = PORT_SPI_MOSI_PIN,
        .miso_io_num = PORT_SPI_MISO_PIN,
        .sclk_io_num = PORT_SPI_SCLK_PIN,
        .quadwp_io_num = PORT_SPI_PIN_UNUSED,
        .quadhd_io_num = PORT_SPI_PIN_UNUSED,
        .max_transfer_sz = (int)PORT_SPI_MAX_TRANSFER,
    };
    const spi_device_interface_config_t dev_cfg = {
        .mode = PORT_SPI_MODE,
        .clock_speed_hz = PORT_SPI_CLOCK_HZ,
        .spics_io_num = PORT_SPI_CS_PIN,
        .queue_size = PORT_SPI_QUEUE_SIZE,
    };

    esp_err_t err = spi_bus_initialize(PORT_SPI_HOST, &bus_cfg, SPI_DMA_CH_AUTO);
    if (err == ESP_OK) {
        err = spi_bus_add_device(PORT_SPI_HOST, &dev_cfg, &s_dev);
    }
    return port_map_err(err);
}

const hal_spi_t *port_esp32_spi(void)
{
    return &s_spi;
}
