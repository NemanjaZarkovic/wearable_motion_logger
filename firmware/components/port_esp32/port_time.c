/*
 * hal_time on esp_timer (64-bit microseconds since boot).
 */
#include <stdint.h>

#include "esp_timer.h"

#include "port_esp32.h"

#define PORT_TIME_US_PER_MS 1000

static uint32_t time_port_now_ms(void)
{
    /* Truncation to 32 bits is intended: callers compare with unsigned wrap-around. */
    return (uint32_t)(esp_timer_get_time() / PORT_TIME_US_PER_MS);
}

static const hal_time_t s_time = {
    .now_ms = time_port_now_ms,
};

const hal_time_t *port_esp32_time(void)
{
    return &s_time;
}
