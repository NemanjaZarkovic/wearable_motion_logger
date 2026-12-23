/*
 * Tests for the CLI line assembler and command parser.
 */
#include "unity.h"

#include "cli.h"

#define UNTOUCHED 0xDEADBEEFU

static cli_t s_cli;
static uint32_t s_value;

void setUp(void)
{
    s_cli = (cli_t){0};
    s_value = UNTOUCHED;
}

void tearDown(void)
{
}

/* Feeds a string and returns the result of its last character; earlier ones must be CLI_NONE. */
static cli_result_t feed(const char *s)
{
    cli_result_t result = CLI_NONE;

    for (; *s != '\0'; s++) {
        TEST_ASSERT_EQUAL_INT(CLI_NONE, result);
        result = cli_feed(&s_cli, *s, &s_value);
    }
    return result;
}

static void assert_set(cli_result_t expected, uint32_t value, const char *line)
{
    s_value = UNTOUCHED;
    TEST_ASSERT_EQUAL_INT_MESSAGE(expected, feed(line), line);
    TEST_ASSERT_EQUAL_UINT32_MESSAGE(value, s_value, line);
}

static void test_every_terminator_ends_a_line(void)
{
    TEST_ASSERT_EQUAL_INT(CLI_HELP, feed("help\r"));
    TEST_ASSERT_EQUAL_INT(CLI_NONE, feed("\n")); /* the LF of a CRLF is an empty line */
    TEST_ASSERT_EQUAL_INT(CLI_STATUS, feed("status\n"));
    TEST_ASSERT_EQUAL_INT(CLI_REBOOT, feed("reboot;"));
    TEST_ASSERT_EQUAL_INT(CLI_IMU, feed("imu;"));
}

static void test_surrounding_spaces_are_ignored(void)
{
    TEST_ASSERT_EQUAL_INT(CLI_HELP, feed("  help  ;"));
    TEST_ASSERT_EQUAL_INT(CLI_NONE, feed("   ;"));
}

static void test_backspace_edits_the_line(void)
{
    TEST_ASSERT_EQUAL_INT(CLI_HELP, feed("\bhelx\bp;"));
    TEST_ASSERT_EQUAL_INT(CLI_HELP, feed("hh\x7F"
                                         "elp;"));
}

static void test_unknown_commands(void)
{
    TEST_ASSERT_EQUAL_INT(CLI_ERR_UNKNOWN, feed("foo;"));
    TEST_ASSERT_EQUAL_INT(CLI_ERR_UNKNOWN, feed("set;"));
    TEST_ASSERT_EQUAL_INT(CLI_ERR_UNKNOWN, feed("set thrx 3;"));
    TEST_ASSERT_EQUAL_INT(CLI_ERR_UNKNOWN, feed("reboot now;"));
}

static void test_set_thr_valid(void)
{
    assert_set(CLI_SET_THR, 3000U, "set thr 3;");
    assert_set(CLI_SET_THR, 3000U, "set thr 3.0;");
    assert_set(CLI_SET_THR, 2550U, "set thr 2.55;");
    assert_set(CLI_SET_THR, 2125U, "set thr 2.125;");
    assert_set(CLI_SET_THR, CLI_THR_MIN_MG, "set thr 1.5;");
    assert_set(CLI_SET_THR, CLI_THR_MAX_MG, "set thr 8;");
}

static void test_set_thr_invalid(void)
{
    static const char *const lines[] = {
        "set thr;",       "set thr .5;",      "set thr 3.;",     "set thr abc;",
        "set thr -3;",    "set thr 3 4;",     "set thr 2.1255;", "set thr 1.499;",
        "set thr 8.001;", "set thr 4294970;", /* would wrap to 2704 mg */
    };

    for (size_t i = 0U; i < (sizeof(lines) / sizeof(lines[0])); i++) {
        assert_set(CLI_ERR_VALUE, UNTOUCHED, lines[i]);
    }
}

static void test_set_timeout(void)
{
    assert_set(CLI_SET_TIMEOUT, CLI_TIMEOUT_MIN_S, "set timeout 10;");
    assert_set(CLI_SET_TIMEOUT, CLI_TIMEOUT_MAX_S, "set timeout 3600;");
    assert_set(CLI_ERR_VALUE, UNTOUCHED, "set timeout 9;");
    assert_set(CLI_ERR_VALUE, UNTOUCHED, "set timeout 3601;");
    assert_set(CLI_ERR_VALUE, UNTOUCHED, "set timeout 10.5;");
    assert_set(CLI_ERR_VALUE, UNTOUCHED, "set timeout;");
}

static void test_too_long_line_is_dropped_whole(void)
{
    /* Trailing spaces would be trimmed, so a truncated line would run as "reboot". */
    TEST_ASSERT_EQUAL_INT(CLI_ERR_TOO_LONG, feed("reboot                                   x;"));
    TEST_ASSERT_EQUAL_INT(CLI_HELP, feed("help;"));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_every_terminator_ends_a_line);
    RUN_TEST(test_surrounding_spaces_are_ignored);
    RUN_TEST(test_backspace_edits_the_line);
    RUN_TEST(test_unknown_commands);
    RUN_TEST(test_set_thr_valid);
    RUN_TEST(test_set_thr_invalid);
    RUN_TEST(test_set_timeout);
    RUN_TEST(test_too_long_line_is_dropped_whole);
    return UNITY_END();
}
