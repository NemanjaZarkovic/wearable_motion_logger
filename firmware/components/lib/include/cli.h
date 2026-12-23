#ifndef CLI_H
#define CLI_H

/*
 * CLI line assembler and command parser. Feed it received characters; it returns a parsed
 * command when a line ends. Executing the command and printing are up to the caller.
 *
 * A line ends with '\r', '\n' or ';' (the Wokwi serial monitor does not append newlines).
 *
 * Pure C, no ESP-IDF or HAL dependencies.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define CLI_LINE_SIZE 32U /* including the terminating NUL */

#define CLI_THR_MIN_MG 1500U
#define CLI_THR_MAX_MG 8000U
#define CLI_TIMEOUT_MIN_S 10U
#define CLI_TIMEOUT_MAX_S 3600U

typedef enum {
    CLI_NONE = 0, /* line not finished yet, or empty */
    CLI_HELP,
    CLI_STATUS,
    CLI_IMU,
    CLI_SET_THR,     /* value: impact threshold in mg */
    CLI_SET_TIMEOUT, /* value: inactivity timeout in seconds */
    CLI_REBOOT,
    CLI_ERR_UNKNOWN,
    CLI_ERR_VALUE, /* argument missing, malformed or out of range */
    CLI_ERR_TOO_LONG
} cli_result_t;

/* Zero-initialise before use. */
typedef struct {
    char line[CLI_LINE_SIZE];
    size_t len;
    bool overflow; /* the whole line is discarded, never run truncated */
} cli_t;

/**
 * Process one received character. Backspace (0x08, 0x7F) deletes the last one.
 * @param cli   parser state
 * @param c     received character
 * @param value output for CLI_SET_*; left untouched for every other result
 * @return the parsed command or error when `c` ends a non-empty line, otherwise CLI_NONE
 */
cli_result_t cli_feed(cli_t *cli, char c, uint32_t *value);

#endif /* CLI_H */
