/*
 * hal_i2c on the ESP-IDF v5.x I2C master driver (driver/i2c_master.h).
 * Device handles are created lazily per 7-bit address in a fixed table.
 * Not thread-safe: the I2C bus is owned by one task (sensor_task).
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "driver/i2c_master.h"

#include "port_esp32.h"
#include "port_esp32_priv.h"

#define PORT_I2C_PORT I2C_NUM_0
#define PORT_I2C_GLITCH_IGNORE_CNT 7U /* value used by the ESP-IDF examples */
#define PORT_I2C_TIMEOUT_MS 50
#define PORT_I2C_MAX_DEVICES 2U
#define PORT_I2C_MAX_WRITE 16U /* data bytes per write_reg, register byte excluded */
#define PORT_I2C_REG_LEN 1U
#define PORT_I2C_ADDR_MAX 0x7FU /* 7-bit addressing */
#define PORT_I2C_ADDR_MPU6050 0x68U

typedef struct {
    bool used;
    uint8_t addr;
    i2c_master_dev_handle_t handle;
} i2c_port_dev_t;

static i2c_master_bus_handle_t s_bus = NULL;
static i2c_port_dev_t s_devs[PORT_I2C_MAX_DEVICES];

static hal_status_t i2c_port_get_dev(uint8_t dev_addr, i2c_master_dev_handle_t *out)
{
    size_t i;

    if ((s_bus == NULL) || (dev_addr > PORT_I2C_ADDR_MAX)) {
        return HAL_ERR_PARAM;
    }
    for (i = 0U; i < PORT_I2C_MAX_DEVICES; i++) {
        if (s_devs[i].used && (s_devs[i].addr == dev_addr)) {
            *out = s_devs[i].handle;
            return HAL_OK;
        }
    }
    for (i = 0U; i < PORT_I2C_MAX_DEVICES; i++) {
        if (!s_devs[i].used) {
            const i2c_device_config_t cfg = {
                .dev_addr_length = I2C_ADDR_BIT_LEN_7,
                .device_address = dev_addr,
                .scl_speed_hz = PORT_I2C_SPEED_HZ,
            };
            esp_err_t err = i2c_master_bus_add_device(s_bus, &cfg, &s_devs[i].handle);
            if (err != ESP_OK) {
                return port_map_err(err);
            }
            s_devs[i].used = true;
            s_devs[i].addr = dev_addr;
            *out = s_devs[i].handle;
            return HAL_OK;
        }
    }
    return HAL_ERR_BUSY; /* device table full */
}

static hal_status_t i2c_port_write_reg(uint8_t dev_addr, uint8_t reg, const uint8_t *data,
                                       size_t len)
{
    uint8_t buf[PORT_I2C_REG_LEN + PORT_I2C_MAX_WRITE];
    i2c_master_dev_handle_t dev;

    if ((len > PORT_I2C_MAX_WRITE) || ((data == NULL) && (len > 0U))) {
        return HAL_ERR_PARAM;
    }
    hal_status_t status = i2c_port_get_dev(dev_addr, &dev);
    if (status != HAL_OK) {
        return status;
    }
    buf[0] = reg;
    if (len > 0U) {
        (void)memcpy(&buf[PORT_I2C_REG_LEN], data, len);
    }
    return port_map_err(i2c_master_transmit(dev, buf, PORT_I2C_REG_LEN + len, PORT_I2C_TIMEOUT_MS));
}

static hal_status_t i2c_port_read_reg(uint8_t dev_addr, uint8_t reg, uint8_t *data, size_t len)
{
    i2c_master_dev_handle_t dev;

    if ((data == NULL) || (len == 0U)) {
        return HAL_ERR_PARAM;
    }
    hal_status_t status = i2c_port_get_dev(dev_addr, &dev);
    if (status != HAL_OK) {
        return status;
    }
    /* Write the register address, repeated START, then read len bytes. */
    return port_map_err(
        i2c_master_transmit_receive(dev, &reg, PORT_I2C_REG_LEN, data, len, PORT_I2C_TIMEOUT_MS));
}

static const hal_i2c_t s_i2c = {
    .write_reg = i2c_port_write_reg,
    .read_reg = i2c_port_read_reg,
};

hal_status_t port_i2c_init(void)
{
    const i2c_master_bus_config_t cfg = {
        .i2c_port = PORT_I2C_PORT,
        .sda_io_num = PORT_I2C_SDA_PIN,
        .scl_io_num = PORT_I2C_SCL_PIN,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = PORT_I2C_GLITCH_IGNORE_CNT,
        .flags.enable_internal_pullup = true,
    };
    i2c_master_dev_handle_t dev;
    hal_status_t status = port_map_err(i2c_new_master_bus(&cfg, &s_bus));

    if (status == HAL_OK) {
        /* Allocate the device now, so nothing is allocated after init. */
        status = i2c_port_get_dev(PORT_I2C_ADDR_MPU6050, &dev);
    }
    return status;
}

const hal_i2c_t *port_esp32_i2c(void)
{
    return &s_i2c;
}
