/*
 * CLI task: reads UART0, echoes the input and runs the commands parsed by lib/cli.
 */
#include "cli_task.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "cli.h"
#include "port_esp32.h"
#include "sensor_task.h"

#define CLI_TASK_STACK_BYTES 4096U
#define CLI_TASK_PRIORITY 2U
#define MS_PER_S 1000U
#define MG_PER_G 1000U
#define MILLI 1000

#define DEFAULT_THR_MG 2500U
#define DEFAULT_TIMEOUT_S 60U

/* Owned by cli_task until other tasks need the config; then it moves behind a mutex. */
static uint32_t s_thr_mg = DEFAULT_THR_MG;
static uint32_t s_timeout_s = DEFAULT_TIMEOUT_S;

static void print_config(void)
{
    printf("thr=%lu.%03lu timeout=%lu\n", (unsigned long)(s_thr_mg / MG_PER_G),
           (unsigned long)(s_thr_mg % MG_PER_G), (unsigned long)s_timeout_s);
}

/* Prints a value given in thousandths, e.g. " ax=-0.500". */
static void print_milli(const char *name, int32_t milli)
{
    printf(" %s=%s%ld.%03ld", name, (milli < 0) ? "-" : "", labs(milli / MILLI),
           labs(milli % MILLI));
}

static void print_imu(void)
{
    const sensor_report_t report = sensor_task_latest();

    if (!report.valid) {
        printf("error: sensor not responding\n");
        return;
    }
    printf("[IMU]");
    print_milli("ax", report.sample.accel_mg[0]);
    print_milli("ay", report.sample.accel_mg[1]);
    print_milli("az", report.sample.accel_mg[2]);
    print_milli("gx", report.sample.gyro_mdps[0]);
    print_milli("gy", report.sample.gyro_mdps[1]);
    print_milli("gz", report.sample.gyro_mdps[2]);
    print_milli("temp", report.sample.temp_mc);
    printf("\n");
}

static void echo(char c, size_t line_len)
{
    if ((c == '\r') || (c == '\n')) {
        if (line_len > 0U) {
            printf("\n");
        }
    } else if (c == ';') {
        printf(";\n");
    } else if ((c == '\b') || (c == '\x7F')) {
        if (line_len > 0U) {
            printf("\b \b");
        }
    } else if ((c >= ' ') && (c <= '~')) {
        putchar(c);
    } else {
        /* other control characters are not echoed */
    }
}

static void run(cli_result_t result, uint32_t value)
{
    switch (result) {
    case CLI_HELP:
        printf("help\n"
               "status\n"
               "imu              acceleration [g], rotation [deg/s], temperature [C]\n"
               "set thr <g>      impact threshold, 1.5 to 8\n"
               "set timeout <s>  inactivity timeout, 10 to 3600\n"
               "reboot\n");
        break;
    case CLI_STATUS:
        printf("uptime=%lu sensor_errors=%lu ",
               (unsigned long)(port_esp32_time()->now_ms() / MS_PER_S),
               (unsigned long)sensor_task_latest().errors);
        print_config();
        break;
    case CLI_IMU:
        print_imu();
        break;
    case CLI_SET_THR:
        s_thr_mg = value;
        print_config();
        break;
    case CLI_SET_TIMEOUT:
        s_timeout_s = value;
        print_config();
        break;
    case CLI_REBOOT:
        printf("rebooting\n");
        esp_restart(); /* waits for the UART TX FIFO to drain */
        break;
    case CLI_ERR_VALUE:
        printf("error: bad value, see help\n");
        break;
    case CLI_ERR_TOO_LONG:
        printf("error: line too long\n");
        break;
    case CLI_ERR_UNKNOWN:
    case CLI_NONE:
    default:
        printf("error: unknown command, see help\n");
        break;
    }
}

static void cli_task(void *arg)
{
    const hal_uart_t *uart = port_esp32_uart();
    cli_t cli = {0};
    uint8_t byte = 0U;
    uint32_t value = 0U;

    (void)arg;
    printf("> ");
    fflush(stdout);
    for (;;) {
        if (uart->read(&byte, 1U, UINT32_MAX) == 1U) {
            echo((char)byte, cli.len);
            const cli_result_t result = cli_feed(&cli, (char)byte, &value);
            if (result != CLI_NONE) {
                run(result, value);
                printf("> ");
            }
            fflush(stdout);
        }
    }
}

bool cli_task_start(void)
{
    return xTaskCreate(cli_task, "cli", CLI_TASK_STACK_BYTES, NULL, CLI_TASK_PRIORITY, NULL) ==
           pdPASS;
}
