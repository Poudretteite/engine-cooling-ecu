#include "console.h"
#include "cooling.h"
#include "hal_fake.h"
#include "sensor_diag.h"
#include "unity.h"

#define SHORT_MV 0u
#define OPEN_MV  3300u

/* Sensor voltage for a temperature in 0.1 degC. */
#define DC(dc) ((uint16_t)((dc) + 900))

static console_t console;
static char reply[CONSOLE_REPLY_SIZE];

void setUp(void)
{
    hal_fake_reset();
    cooling_init();
    console_init(&console);
    reply[0] = '\0';
}

void tearDown(void)
{
}

static void run(uint16_t mv, uint32_t duration_ms)
{
    fake_sensor_mv = mv;
    for (uint32_t t = 0u; t < duration_ms; t += 10u) {
        fake_time_ms += 10u;
        cooling_update();
    }
}

/* Types the text and returns the number of replies. */
static uint32_t type(const char *text)
{
    uint32_t replies = 0u;

    for (const char *c = text; *c != '\0'; c++) {
        if (console_input(&console, *c, reply, sizeof(reply))) {
            replies++;
        }
    }
    return replies;
}

/* REQ-042 */
static void test_status(void)
{
    run(DC(955), 100u);
    TEST_ASSERT_EQUAL_UINT32(1u, type("status\n"));
    TEST_ASSERT_EQUAL_STRING("state NORMAL, temp 95.5 C, fan 52 %", reply);
}

static void test_status_names_every_state(void)
{
    run(DC(1080), 1000u);
    (void)type("status\n");
    TEST_ASSERT_EQUAL_STRING("state WARNING, temp 108.0 C, fan 100 %", reply);

    run(DC(1200), 1000u);
    (void)type("status\n");
    TEST_ASSERT_EQUAL_STRING("state OVERHEAT, temp 120.0 C, fan 100 %", reply);

    run(SHORT_MV, 600u);
    (void)type("status\n");
    TEST_ASSERT_EQUAL_STRING("state SENSOR_FAULT, temp --- C, fan 100 %", reply);
}

static void test_status_shows_negative_temperature(void)
{
    run(DC(-5), 100u);
    (void)type("status\n");
    TEST_ASSERT_EQUAL_STRING("state NORMAL, temp -0.5 C, fan 0 %", reply);

    run(DC(-123), 100u);
    (void)type("status\n");
    TEST_ASSERT_EQUAL_STRING("state NORMAL, temp -12.3 C, fan 0 %", reply);
}

static void test_dtc(void)
{
    (void)type("dtc\n");
    TEST_ASSERT_EQUAL_STRING("dtc none", reply);

    run(SHORT_MV, 600u);
    (void)type("dtc\n");
    TEST_ASSERT_EQUAL_STRING("dtc SENSOR_SHORT", reply);

    run(OPEN_MV, 600u);
    (void)type("dtc\n");
    TEST_ASSERT_EQUAL_STRING("dtc SENSOR_SHORT SENSOR_OPEN", reply);
}

/* REQ-015 */
static void test_clear(void)
{
    run(OPEN_MV, 600u);
    (void)type("clear\n");
    TEST_ASSERT_EQUAL_STRING("refused, the fault is still active", reply);
    TEST_ASSERT_EQUAL_HEX8(DTC_SENSOR_OPEN, cooling_get_status().dtc);

    run(DC(200), 2100u);
    (void)type("clear\n");
    TEST_ASSERT_EQUAL_STRING("cleared", reply);
    TEST_ASSERT_EQUAL_HEX8(0u, cooling_get_status().dtc);
}

static void test_unknown_command(void)
{
    TEST_ASSERT_EQUAL_UINT32(1u, type("statu\n"));
    TEST_ASSERT_EQUAL_STRING("unknown command, use: status, dtc, clear", reply);
}

static void test_every_line_ending_gives_one_reply(void)
{
    TEST_ASSERT_EQUAL_UINT32(1u, type("dtc\r"));
    TEST_ASSERT_EQUAL_UINT32(1u, type("dtc\r\n"));
    TEST_ASSERT_EQUAL_UINT32(0u, type("\r\n\n"));
    TEST_ASSERT_EQUAL_UINT32(0u, type("dtc")); /* not finished */
}

static void test_too_long_line_is_rejected_and_forgotten(void)
{
    TEST_ASSERT_EQUAL_UINT32(1u, type("a line much longer than the buffer\n"));
    TEST_ASSERT_EQUAL_STRING("unknown command, use: status, dtc, clear", reply);

    TEST_ASSERT_EQUAL_UINT32(1u, type("dtc\n"));
    TEST_ASSERT_EQUAL_STRING("dtc none", reply);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_status);
    RUN_TEST(test_status_names_every_state);
    RUN_TEST(test_status_shows_negative_temperature);
    RUN_TEST(test_dtc);
    RUN_TEST(test_clear);
    RUN_TEST(test_unknown_command);
    RUN_TEST(test_every_line_ending_gives_one_reply);
    RUN_TEST(test_too_long_line_is_rejected_and_forgotten);
    return UNITY_END();
}
