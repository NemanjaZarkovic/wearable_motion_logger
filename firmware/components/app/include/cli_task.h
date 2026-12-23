#ifndef CLI_TASK_H
#define CLI_TASK_H

#include <stdbool.h>

/* Starts the UART CLI task. Call once, after port_esp32_init(). Returns false if out of memory. */
bool cli_task_start(void);

#endif /* CLI_TASK_H */
