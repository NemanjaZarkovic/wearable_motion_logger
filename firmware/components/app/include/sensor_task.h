#ifndef SENSOR_TASK_H
#define SENSOR_TASK_H

#include <stdbool.h>
#include <stdint.h>

#include "mpu6050.h"

typedef struct {
    mpu6050_sample_t sample;
    uint32_t errors; /* failed reads and init attempts since boot */
    bool valid;      /* false while the sensor is not responding */
} sensor_report_t;

/*
 * Starts the 100 Hz sensor task, the only user of the I2C bus. Call once, after
 * port_esp32_init(). Returns false if out of memory.
 */
bool sensor_task_start(void);

/* Latest report; callable from any task once sensor_task_start() has returned true. */
sensor_report_t sensor_task_latest(void);

/* Impact threshold of the fall detector in mg; callable from any task. */
void sensor_task_set_threshold(uint32_t mg);
uint32_t sensor_task_threshold(void);

#endif /* SENSOR_TASK_H */
