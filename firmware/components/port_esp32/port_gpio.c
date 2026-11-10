/*
 * hal_gpio on the ESP-IDF GPIO driver (driver/gpio.h).
 * ISR callbacks run in interrupt context; place them in IRAM (IRAM_ATTR) on the caller side.
 */
#include <stdbool.h>
#include <stdint.h>

#include "driver/gpio.h"

#include "port_esp32.h"
#include "port_esp32_priv.h"

#define PORT_GPIO_ISR_FLAGS 0 /* default interrupt allocation flags */
#define PORT_GPIO_LEVEL_LOW 0U
#define PORT_GPIO_LEVEL_HIGH 1U

/*
 * Range check first: the ESP-IDF validity macros shift 1ULL by the pin number,
 * which is undefined for pin >= 64.
 */
static bool gpio_port_valid(uint8_t pin)
{
    return (pin < (uint8_t)GPIO_NUM_MAX) && GPIO_IS_VALID_GPIO((gpio_num_t)pin);
}

static bool gpio_port_valid_output(uint8_t pin)
{
    return (pin < (uint8_t)GPIO_NUM_MAX) && GPIO_IS_VALID_OUTPUT_GPIO((gpio_num_t)pin);
}

static hal_status_t gpio_port_config(uint8_t pin, gpio_mode_t mode, bool pull_up)
{
    const gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << pin),
        .mode = mode,
        .pull_up_en = pull_up ? GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    return port_map_err(gpio_config(&cfg));
}

static hal_status_t gpio_port_config_output(uint8_t pin)
{
    if (!gpio_port_valid_output(pin)) {
        return HAL_ERR_PARAM;
    }
    return gpio_port_config(pin, GPIO_MODE_OUTPUT, false);
}

static hal_status_t gpio_port_config_input(uint8_t pin, bool pull_up)
{
    if (!gpio_port_valid(pin)) {
        return HAL_ERR_PARAM;
    }
    return gpio_port_config(pin, GPIO_MODE_INPUT, pull_up);
}

static hal_status_t gpio_port_write(uint8_t pin, bool level)
{
    if (!gpio_port_valid_output(pin)) {
        return HAL_ERR_PARAM;
    }
    return port_map_err(
        gpio_set_level((gpio_num_t)pin, level ? PORT_GPIO_LEVEL_HIGH : PORT_GPIO_LEVEL_LOW));
}

static bool gpio_port_read(uint8_t pin)
{
    /* An invalid pin reads as low (the bool interface has no error channel). */
    return gpio_port_valid(pin) && (gpio_get_level((gpio_num_t)pin) != 0);
}

static hal_status_t gpio_port_attach_isr(uint8_t pin, hal_gpio_edge_t edge, hal_gpio_isr_cb_t cb,
                                         void *arg)
{
    gpio_int_type_t type;

    if ((cb == NULL) || !gpio_port_valid(pin)) {
        return HAL_ERR_PARAM;
    }
    switch (edge) {
    case HAL_GPIO_EDGE_RISING:
        type = GPIO_INTR_POSEDGE;
        break;
    case HAL_GPIO_EDGE_FALLING:
        type = GPIO_INTR_NEGEDGE;
        break;
    case HAL_GPIO_EDGE_ANY:
        type = GPIO_INTR_ANYEDGE;
        break;
    default:
        return HAL_ERR_PARAM;
    }

    esp_err_t err = gpio_set_intr_type((gpio_num_t)pin, type);
    if (err == ESP_OK) {
        err = gpio_isr_handler_add((gpio_num_t)pin, cb, arg);
    }
    if (err == ESP_OK) {
        err = gpio_intr_enable((gpio_num_t)pin);
        if (err != ESP_OK) {
            /* Roll back the handler; the original error is what we report, so the
             * result of the removal is deliberately ignored. */
            (void)gpio_isr_handler_remove((gpio_num_t)pin);
        }
    }
    return port_map_err(err);
}

static const hal_gpio_t s_gpio = {
    .config_output = gpio_port_config_output,
    .config_input = gpio_port_config_input,
    .write = gpio_port_write,
    .read = gpio_port_read,
    .attach_isr = gpio_port_attach_isr,
};

hal_status_t port_gpio_init(void)
{
    /* Per-pin ISR dispatch; called exactly once from port_esp32_init(). */
    return port_map_err(gpio_install_isr_service(PORT_GPIO_ISR_FLAGS));
}

const hal_gpio_t *port_esp32_gpio(void)
{
    return &s_gpio;
}
