#include "cooling_state.h"
#include "unity.h"

static cooling_state_machine_t machine;
static uint32_t now_ms;

void setUp(void)
{
    cooling_state_init(&machine);
    now_ms = 1000u;
}

void tearDown(void)
{
}

/* Keeps one temperature for the given time. */
static void hold(int16_t temp_dc, uint32_t duration_ms)
{
    cooling_state_update(&machine, temp_dc, false, now_ms);
    now_ms += duration_ms;
    cooling_state_update(&machine, temp_dc, false, now_ms);
}

static void go_to_warning(void)
{
    hold(1060, 500u);
    TEST_ASSERT_EQUAL(COOLING_WARNING, machine.state);
}

static void go_to_overheat(void)
{
    go_to_warning();
    hold(1160, 500u);
    TEST_ASSERT_EQUAL(COOLING_OVERHEAT, machine.state);
}

static void test_starts_in_normal(void)
{
    TEST_ASSERT_EQUAL(COOLING_NORMAL, machine.state);
}

/* REQ-030 */
static void test_normal_to_warning_above_105_degrees(void)
{
    hold(1050, 5000u);
    TEST_ASSERT_EQUAL(COOLING_NORMAL, machine.state);

    hold(1051, 499u);
    TEST_ASSERT_EQUAL(COOLING_NORMAL, machine.state);

    hold(1051, 1u);
    TEST_ASSERT_EQUAL(COOLING_WARNING, machine.state);
}

/* REQ-031 */
static void test_warning_to_overheat_above_115_degrees(void)
{
    go_to_warning();

    hold(1150, 5000u);
    TEST_ASSERT_EQUAL(COOLING_WARNING, machine.state);

    hold(1151, 499u);
    TEST_ASSERT_EQUAL(COOLING_WARNING, machine.state);

    hold(1151, 1u);
    TEST_ASSERT_EQUAL(COOLING_OVERHEAT, machine.state);
}

/* REQ-032 */
static void test_overheat_to_warning_below_110_degrees(void)
{
    go_to_overheat();

    hold(1100, 5000u);
    TEST_ASSERT_EQUAL(COOLING_OVERHEAT, machine.state);

    hold(1099, 500u);
    TEST_ASSERT_EQUAL(COOLING_WARNING, machine.state);
}

/* REQ-033 */
static void test_warning_to_normal_below_100_degrees(void)
{
    go_to_warning();

    hold(1000, 5000u);
    TEST_ASSERT_EQUAL(COOLING_WARNING, machine.state);

    hold(999, 500u);
    TEST_ASSERT_EQUAL(COOLING_NORMAL, machine.state);
}

static void test_short_drop_restarts_confirmation(void)
{
    hold(1060, 400u);
    hold(1040, 10u);
    hold(1060, 499u);
    TEST_ASSERT_EQUAL(COOLING_NORMAL, machine.state);

    hold(1060, 1u);
    TEST_ASSERT_EQUAL(COOLING_WARNING, machine.state);
}

static void test_very_high_temperature_still_goes_through_warning(void)
{
    hold(1300, 500u);
    TEST_ASSERT_EQUAL(COOLING_WARNING, machine.state);

    hold(1300, 500u);
    TEST_ASSERT_EQUAL(COOLING_OVERHEAT, machine.state);
}

/* REQ-013 */
static void test_sensor_fault_acts_at_once_from_every_state(void)
{
    cooling_state_update(&machine, 900, true, now_ms);
    TEST_ASSERT_EQUAL(COOLING_SENSOR_FAULT, machine.state);

    cooling_state_init(&machine);
    go_to_warning();
    cooling_state_update(&machine, 1060, true, now_ms);
    TEST_ASSERT_EQUAL(COOLING_SENSOR_FAULT, machine.state);

    cooling_state_init(&machine);
    go_to_overheat();
    cooling_state_update(&machine, 1160, true, now_ms);
    TEST_ASSERT_EQUAL(COOLING_SENSOR_FAULT, machine.state);
}

/* REQ-014 */
static void test_after_fault_starts_again_from_normal(void)
{
    go_to_overheat();
    cooling_state_update(&machine, 1160, true, now_ms);

    hold(1160, 499u);
    TEST_ASSERT_EQUAL(COOLING_NORMAL, machine.state);

    hold(1160, 1u);
    TEST_ASSERT_EQUAL(COOLING_WARNING, machine.state);
}

static void test_confirmation_works_when_time_wraps_around(void)
{
    now_ms = UINT32_MAX - 99u; /* 100 ms before the wrap */

    hold(1060, 499u);
    TEST_ASSERT_EQUAL(COOLING_NORMAL, machine.state);

    hold(1060, 1u);
    TEST_ASSERT_EQUAL(COOLING_WARNING, machine.state);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_starts_in_normal);
    RUN_TEST(test_normal_to_warning_above_105_degrees);
    RUN_TEST(test_warning_to_overheat_above_115_degrees);
    RUN_TEST(test_overheat_to_warning_below_110_degrees);
    RUN_TEST(test_warning_to_normal_below_100_degrees);
    RUN_TEST(test_short_drop_restarts_confirmation);
    RUN_TEST(test_very_high_temperature_still_goes_through_warning);
    RUN_TEST(test_sensor_fault_acts_at_once_from_every_state);
    RUN_TEST(test_after_fault_starts_again_from_normal);
    RUN_TEST(test_confirmation_works_when_time_wraps_around);
    return UNITY_END();
}
