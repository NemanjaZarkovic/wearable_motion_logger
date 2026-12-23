/*
 * Firmware entry point: initialises the port, starts the tasks and blinks the status LED.
 */
#include <stdbool.h>
#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "cli_task.h"
#include "port_esp32.h"
#include "sensor_task.h"

#define PIN_STATUS_LED 26U /* docs/HARDWARE.md: status LED via 220 ohm */
#define BLINK_PERIOD_MS 500U

void app_main(void)
{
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

    if (!sensor_task_start() || !cli_task_start()) {
        printf("[ERROR] task start failed\n");
        return;
    }

    for (;;) {
        led_on = !led_on;
        status = gpio->write(PIN_STATUS_LED, led_on);
        if (status != HAL_OK) {
            printf("[ERROR] led write failed: %d\n", (int)status);
            return;
        }
        vTaskDelay(pdMS_TO_TICKS(BLINK_PERIOD_MS));
    }
}
