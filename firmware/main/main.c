/*
 * Firmware skeleton: blinks the status LED and prints a tick counter on UART0.
 * Uses ESP-IDF GPIO directly; later replaced by hal_gpio (see docs/ARCHITECTURE.md).
 */
#include <stdint.h>
#include <stdio.h>

#include "driver/gpio.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define PIN_STATUS_LED  GPIO_NUM_26 /* docs/HARDWARE.md: status LED via 220 ohm */
#define BLINK_PERIOD_MS 500U
#define LED_ON          1U
#define LED_OFF         0U

static esp_err_t led_init(void)
{
    esp_err_t err = gpio_reset_pin(PIN_STATUS_LED);
    if (err == ESP_OK) {
        err = gpio_set_direction(PIN_STATUS_LED, GPIO_MODE_OUTPUT);
    }
    return err;
}

void app_main(void)
{
    uint32_t tick = 0U;
    uint32_t led_level = LED_OFF;

    printf("[BOOT] wearable-motion-logger\n");

    esp_err_t err = led_init();
    if (err != ESP_OK) {
        printf("[ERROR] led_init failed: %s\n", esp_err_to_name(err));
        return;
    }

    for (;;) {
        led_level = (led_level == LED_OFF) ? LED_ON : LED_OFF;
        err = gpio_set_level(PIN_STATUS_LED, led_level);
        if (err != ESP_OK) {
            printf("[ERROR] gpio_set_level failed: %s\n", esp_err_to_name(err));
            return;
        }
        printf("[BOOT] tick=%lu led=%lu\n", (unsigned long)tick, (unsigned long)led_level);
        tick++;
        vTaskDelay(pdMS_TO_TICKS(BLINK_PERIOD_MS));
    }
}
