/* Monotonic time source. */
#ifndef HAL_TIME_H
#define HAL_TIME_H

#include <stdint.h>

typedef struct {
    uint32_t (*now_ms)(void); /* milliseconds since boot, wraps after ~49.7 days */
} hal_time_t;

#endif /* HAL_TIME_H */
