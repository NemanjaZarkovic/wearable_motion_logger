#include "cli.h"

#include <string.h>

#define MILLI 1000U
#define DECIMAL 10U
#define MAX_WHOLE 9999U /* keeps the milli value far from uint32_t overflow */

static bool is_digit(char c)
{
    return (c >= '0') && (c <= '9');
}

/* Returns the argument of `cmd` ("" if missing), or NULL if the line is another command. */
static const char *arg_of(const char *line, const char *cmd)
{
    const size_t len = strlen(cmd);
    const char *arg = NULL;

    if (strncmp(line, cmd, len) == 0) {
        if (line[len] == '\0') {
            arg = &line[len];
        } else if (line[len] == ' ') {
            arg = &line[len + 1U];
        } else {
            /* longer word: another command */
        }
    }
    return arg;
}

/* Parses "2", "2.5" or "2.125" into thousandths. */
static bool parse_milli(const char *s, uint32_t *milli)
{
    uint32_t whole = 0U;
    uint32_t frac = 0U;

    if (!is_digit(*s)) {
        return false;
    }
    for (; is_digit(*s); s++) {
        whole = (whole * DECIMAL) + (uint32_t)(*s - '0');
        if (whole > MAX_WHOLE) {
            return false;
        }
    }
    if (*s == '.') {
        s++;
        if (!is_digit(*s)) {
            return false;
        }
        for (uint32_t scale = MILLI / DECIMAL; is_digit(*s) && (scale > 0U); scale /= DECIMAL) {
            frac += (uint32_t)(*s - '0') * scale;
            s++;
        }
    }
    *milli = (whole * MILLI) + frac;
    return *s == '\0';
}

static cli_result_t parse_line(const char *line, uint32_t *value)
{
    const char *thr = arg_of(line, "set thr");
    const char *timeout = arg_of(line, "set timeout");
    cli_result_t result = CLI_ERR_UNKNOWN;
    uint32_t milli = 0U;

    if (strcmp(line, "help") == 0) {
        result = CLI_HELP;
    } else if (strcmp(line, "status") == 0) {
        result = CLI_STATUS;
    } else if (strcmp(line, "imu") == 0) {
        result = CLI_IMU;
    } else if (strcmp(line, "reboot") == 0) {
        result = CLI_REBOOT;
    } else if (thr != NULL) {
        result = CLI_ERR_VALUE;
        if (parse_milli(thr, &milli) && (milli >= CLI_THR_MIN_MG) && (milli <= CLI_THR_MAX_MG)) {
            *value = milli;
            result = CLI_SET_THR;
        }
    } else if (timeout != NULL) {
        result = CLI_ERR_VALUE;
        if (parse_milli(timeout, &milli) && ((milli % MILLI) == 0U) &&
            (milli >= (CLI_TIMEOUT_MIN_S * MILLI)) && (milli <= (CLI_TIMEOUT_MAX_S * MILLI))) {
            *value = milli / MILLI;
            result = CLI_SET_TIMEOUT;
        }
    } else {
        /* unknown command */
    }
    return result;
}

cli_result_t cli_feed(cli_t *cli, char c, uint32_t *value)
{
    cli_result_t result = CLI_NONE;

    if ((c == '\r') || (c == '\n') || (c == ';')) {
        while ((cli->len > 0U) && (cli->line[cli->len - 1U] == ' ')) {
            cli->len--;
        }
        cli->line[cli->len] = '\0';
        if (cli->overflow) {
            result = CLI_ERR_TOO_LONG;
        } else if (cli->len > 0U) {
            result = parse_line(cli->line, value);
        } else {
            /* empty line */
        }
        cli->len = 0U;
        cli->overflow = false;
    } else if ((c == '\b') || (c == '\x7F')) {
        if (cli->len > 0U) {
            cli->len--;
        }
    } else if ((c == ' ') && (cli->len == 0U)) {
        /* skip leading spaces, e.g. "help; status;" */
    } else if (cli->len < (CLI_LINE_SIZE - 1U)) {
        cli->line[cli->len] = c;
        cli->len++;
    } else {
        cli->overflow = true;
    }
    return result;
}
