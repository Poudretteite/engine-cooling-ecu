#include "fan.h"
#include "unity.h"

static fan_t fan;

void setUp(void)
{
    fan_init(&fan);
}

void tearDown(void)
{
}

/* REQ-020 */
static void test_fan_starts_above_85_degrees(void)
{
    TEST_ASSERT_EQUAL_UINT8(0u, fan_update(&fan, -400));
    TEST_ASSERT_EQUAL_UINT8(0u, fan_update(&fan, 850));
    TEST_ASSERT_EQUAL_UINT8(20u, fan_update(&fan, 851));
}

/* REQ-020 */
static void test_running_fan_stops_below_80_degrees(void)
{
    (void)fan_update(&fan, 900);

    TEST_ASSERT_EQUAL_UINT8(20u, fan_update(&fan, 850));
    TEST_ASSERT_EQUAL_UINT8(20u, fan_update(&fan, 800));
    TEST_ASSERT_EQUAL_UINT8(0u, fan_update(&fan, 799));
}

/* REQ-020 */
static void test_stopped_fan_stays_off_between_thresholds(void)
{
    (void)fan_update(&fan, 900);
    (void)fan_update(&fan, 790);

    TEST_ASSERT_EQUAL_UINT8(0u, fan_update(&fan, 820));
    TEST_ASSERT_EQUAL_UINT8(0u, fan_update(&fan, 850));
}

/* REQ-021 */
static void test_power_rises_linearly(void)
{
    TEST_ASSERT_EQUAL_UINT8(50u, fan_update(&fan, 950));
    TEST_ASSERT_EQUAL_UINT8(75u, fan_update(&fan, 1000));
    TEST_ASSERT_EQUAL_UINT8(99u, fan_update(&fan, 1049));
    TEST_ASSERT_EQUAL_UINT8(100u, fan_update(&fan, 1050));
    TEST_ASSERT_EQUAL_UINT8(100u, fan_update(&fan, 1600));
}

/* REQ-021 */
static void test_running_fan_never_drops_below_20_percent(void)
{
    TEST_ASSERT_EQUAL_UINT8(20u, fan_update(&fan, 870));
    TEST_ASSERT_EQUAL_UINT8(20u, fan_update(&fan, 890));
    TEST_ASSERT_EQUAL_UINT8(21u, fan_update(&fan, 892));
}

static void test_forced_fan_counts_as_running(void)
{
    TEST_ASSERT_EQUAL_UINT8(100u, fan_force_full(&fan));
    TEST_ASSERT_EQUAL_UINT8(20u, fan_update(&fan, 820));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_fan_starts_above_85_degrees);
    RUN_TEST(test_running_fan_stops_below_80_degrees);
    RUN_TEST(test_stopped_fan_stays_off_between_thresholds);
    RUN_TEST(test_power_rises_linearly);
    RUN_TEST(test_running_fan_never_drops_below_20_percent);
    RUN_TEST(test_forced_fan_counts_as_running);
    return UNITY_END();
}
