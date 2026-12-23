/*
 * Sensor task: polls the MPU6050 at 100 Hz and re-initialises it when it stops responding.
 */
#include "sensor_task.h"

#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#include "port_esp32.h"

#define SENSOR_TASK_STACK_BYTES 3072U
#define SENSOR_TASK_PRIORITY 5U
#define SAMPLE_PERIOD_MS 10U
#define RETRY_PERIOD_MS 1000U
#define MAX_CONSECUTIVE_ERRORS 3U

static QueueHandle_t s_latest; /* one-slot mailbox */

/* Retries until the sensor responds, counting the failures. */
static void bring_up(const hal_i2c_t *i2c, sensor_report_t *report)
{
    mpu6050_status_t status = mpu6050_init(i2c);

    if (status != MPU6050_OK) {
        printf("[SENSOR] fault: %s\n", (status == MPU6050_ERR_ID) ? "wrong id" : "no response");
    }
    while (status != MPU6050_OK) {
        report->errors++;
        (void)xQueueOverwrite(s_latest, report);
        vTaskDelay(pdMS_TO_TICKS(RETRY_PERIOD_MS));
        status = mpu6050_init(i2c);
    }
    printf("[SENSOR] ready\n");
}

static void sensor_task(void *arg)
{
    const hal_i2c_t *i2c = port_esp32_i2c();
    sensor_report_t report = {0};

    (void)arg;
    for (;;) {
        uint32_t consecutive = 0U;

        bring_up(i2c, &report);
        TickType_t last_wake = xTaskGetTickCount();
        while (consecutive < MAX_CONSECUTIVE_ERRORS) {
            vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(SAMPLE_PERIOD_MS));
            if (mpu6050_read(i2c, &report.sample) == MPU6050_OK) {
                consecutive = 0U;
                report.valid = true;
            } else {
                consecutive++;
                report.errors++;
                report.valid = false;
            }
            (void)xQueueOverwrite(s_latest, &report);
        }
        printf("[SENSOR] lost, re-initialising\n");
    }
}

bool sensor_task_start(void)
{
    s_latest = xQueueCreate(1U, sizeof(sensor_report_t));
    return (s_latest != NULL) && (xTaskCreate(sensor_task, "sensor", SENSOR_TASK_STACK_BYTES, NULL,
                                              SENSOR_TASK_PRIORITY, NULL) == pdPASS);
}

sensor_report_t sensor_task_latest(void)
{
    sensor_report_t report = {0};

    (void)xQueuePeek(s_latest, &report, 0U); /* stays zeroed (not valid) before the first report */
    return report;
}
