#include "temperature.h"
#include "unity.h"

static temp_filter_t filter;

void setUp(void)
{
    temp_filter_init(&filter);
}

void tearDown(void)
{
}

static void add_samples(uint8_t count, int16_t temp_dc)
{
    for (uint8_t i = 0u; i < count; i++) {
        temp_filter_add(&filter, temp_dc);
    }
}

/* REQ-002 */
static void test_converts_voltage_linearly(void)
{
    TEST_ASSERT_EQUAL_INT16(-400, temp_from_mv(500u));
    TEST_ASSERT_EQUAL_INT16(0, temp_from_mv(900u));
    TEST_ASSERT_EQUAL_INT16(850, temp_from_mv(1750u));
    TEST_ASSERT_EQUAL_INT16(1050, temp_from_mv(1950u));
    TEST_ASSERT_EQUAL_INT16(1600, temp_from_mv(2500u));
}

/* REQ-002 */
static void test_limits_voltage_outside_range(void)
{
    TEST_ASSERT_EQUAL_INT16(-400, temp_from_mv(0u));
    TEST_ASSERT_EQUAL_INT16(-400, temp_from_mv(499u));
    TEST_ASSERT_EQUAL_INT16(-399, temp_from_mv(501u));
    TEST_ASSERT_EQUAL_INT16(1599, temp_from_mv(2499u));
    TEST_ASSERT_EQUAL_INT16(1600, temp_from_mv(2501u));
    TEST_ASSERT_EQUAL_INT16(1600, temp_from_mv(UINT16_MAX));
}

static void test_empty_filter_returns_zero_and_is_not_ready(void)
{
    TEST_ASSERT_EQUAL_INT16(0, temp_filter_get(&filter));
    TEST_ASSERT_FALSE(temp_filter_is_ready(&filter));
}

static void test_filter_is_ready_after_eight_samples(void)
{
    add_samples(7u, 900);
    TEST_ASSERT_FALSE(temp_filter_is_ready(&filter));

    add_samples(1u, 900);
    TEST_ASSERT_TRUE(temp_filter_is_ready(&filter));
}

static void test_partly_filled_filter_averages_only_stored_samples(void)
{
    temp_filter_add(&filter, 100);
    temp_filter_add(&filter, 300);
    TEST_ASSERT_EQUAL_INT16(200, temp_filter_get(&filter));
}

/* REQ-003 */
static void test_single_spike_is_reduced_eight_times(void)
{
    add_samples(7u, 800);
    temp_filter_add(&filter, 1600);
    TEST_ASSERT_EQUAL_INT16(900, temp_filter_get(&filter));
}

/* REQ-003 */
static void test_new_samples_replace_the_oldest(void)
{
    add_samples(8u, 800);
    add_samples(4u, 1000);
    TEST_ASSERT_EQUAL_INT16(900, temp_filter_get(&filter));

    add_samples(4u, 1000);
    TEST_ASSERT_EQUAL_INT16(1000, temp_filter_get(&filter));
}

static void test_filter_handles_extreme_values(void)
{
    add_samples(8u, INT16_MAX);
    TEST_ASSERT_EQUAL_INT16(INT16_MAX, temp_filter_get(&filter));

    add_samples(8u, INT16_MIN);
    TEST_ASSERT_EQUAL_INT16(INT16_MIN, temp_filter_get(&filter));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_converts_voltage_linearly);
    RUN_TEST(test_limits_voltage_outside_range);
    RUN_TEST(test_empty_filter_returns_zero_and_is_not_ready);
    RUN_TEST(test_filter_is_ready_after_eight_samples);
    RUN_TEST(test_partly_filled_filter_averages_only_stored_samples);
    RUN_TEST(test_single_spike_is_reduced_eight_times);
    RUN_TEST(test_new_samples_replace_the_oldest);
    RUN_TEST(test_filter_handles_extreme_values);
    return UNITY_END();
}
