/*
 * Firmware skeleton: blinks the status LED through hal_gpio and prints a tick counter on UART0.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "port_esp32.h"

#define PIN_STATUS_LED 26U /* docs/HARDWARE.md: status LED via 220 ohm */
#define BLINK_PERIOD_MS 500U

void app_main(void)
{
    uint32_t tick = 0U;
    bool led_on = false;

    printf("[BOOT] wearable-motion-logger\n");

    hal_status_t status = port_esp32_init();
    if (status != HAL_OK) {
        printf("[BOOT] port init failed: %d\n", (int)status);
        return;
    }
    printf("[BOOT] evlog=%s\n", (port_esp32_flash() != NULL) ? "ok" : "missing");

    const hal_gpio_t *gpio = port_esp32_gpio();
    status = gpio->config_output(PIN_STATUS_LED);
    if (status != HAL_OK) {
        printf("[ERROR] led config failed: %d\n", (int)status);
        return;
    }

    for (;;) {
        led_on = !led_on;
        status = gpio->write(PIN_STATUS_LED, led_on);
        if (status != HAL_OK) {
            printf("[ERROR] led write failed: %d\n", (int)status);
            return;
        }
        printf("[BOOT] tick=%lu led=%u\n", (unsigned long)tick, led_on ? 1U : 0U);
        tick++;
        vTaskDelay(pdMS_TO_TICKS(BLINK_PERIOD_MS));
    }
}
