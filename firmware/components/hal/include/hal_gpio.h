/* GPIO interface: digital in/out and edge interrupts. */
#ifndef HAL_GPIO_H
#define HAL_GPIO_H

#include <stdbool.h>
#include <stdint.h>

#include "hal_status.h"

/* Called from interrupt context: keep it minimal (set a flag, notify a task). */
typedef void (*hal_gpio_isr_cb_t)(void *arg);

typedef enum { HAL_GPIO_EDGE_RISING, HAL_GPIO_EDGE_FALLING, HAL_GPIO_EDGE_ANY } hal_gpio_edge_t;

typedef struct {
    hal_status_t (*config_output)(uint8_t pin);
    hal_status_t (*config_input)(uint8_t pin, bool pull_up);
    hal_status_t (*write)(uint8_t pin, bool level);
    bool (*read)(uint8_t pin);
    hal_status_t (*attach_isr)(uint8_t pin, hal_gpio_edge_t edge, hal_gpio_isr_cb_t cb, void *arg);
} hal_gpio_t;

#endif /* HAL_GPIO_H */
