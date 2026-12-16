#include "sensor_diag.h"
#include "unity.h"

#define GOOD_MV  1500u
#define SHORT_MV 0u
#define OPEN_MV  3300u

static sensor_diag_t diag;

void setUp(void)
{
    sensor_diag_init(&diag);
}

void tearDown(void)
{
}

/* Leaves the module with a confirmed short, at time 500 ms. */
static void confirm_short(void)
{
    sensor_diag_update(&diag, SHORT_MV, 0u);
    sensor_diag_update(&diag, SHORT_MV, 500u);
    TEST_ASSERT_EQUAL(SENSOR_SHORT, diag.active);
}

/* REQ-010, REQ-011 */
static void test_classifies_voltage_at_thresholds(void)
{
    TEST_ASSERT_EQUAL(SENSOR_SHORT, sensor_classify(0u));
    TEST_ASSERT_EQUAL(SENSOR_SHORT, sensor_classify(199u));
    TEST_ASSERT_EQUAL(SENSOR_OK, sensor_classify(200u));
    TEST_ASSERT_EQUAL(SENSOR_OK, sensor_classify(3000u));
    TEST_ASSERT_EQUAL(SENSOR_OPEN, sensor_classify(3001u));
}

/* REQ-010 */
static void test_short_is_confirmed_after_500_ms(void)
{
    sensor_diag_update(&diag, SHORT_MV, 1000u);
    sensor_diag_update(&diag, SHORT_MV, 1499u);
    TEST_ASSERT_EQUAL(SENSOR_OK, diag.active);
    TEST_ASSERT_EQUAL_HEX8(0u, diag.dtc);

    sensor_diag_update(&diag, SHORT_MV, 1500u);
    TEST_ASSERT_EQUAL(SENSOR_SHORT, diag.active);
    TEST_ASSERT_EQUAL_HEX8(DTC_SENSOR_SHORT, diag.dtc);
}

/* REQ-011 */
static void test_open_is_confirmed_after_500_ms(void)
{
    sensor_diag_update(&diag, OPEN_MV, 1000u);
    sensor_diag_update(&diag, OPEN_MV, 1499u);
    TEST_ASSERT_EQUAL(SENSOR_OK, diag.active);
    TEST_ASSERT_EQUAL_HEX8(0u, diag.dtc);

    sensor_diag_update(&diag, OPEN_MV, 1500u);
    TEST_ASSERT_EQUAL(SENSOR_OPEN, diag.active);
    TEST_ASSERT_EQUAL_HEX8(DTC_SENSOR_OPEN, diag.dtc);
}

/* REQ-010: "continuously" */
static void test_one_good_sample_restarts_confirmation(void)
{
    sensor_diag_update(&diag, SHORT_MV, 0u);
    sensor_diag_update(&diag, GOOD_MV, 400u);
    sensor_diag_update(&diag, SHORT_MV, 410u);
    sensor_diag_update(&diag, SHORT_MV, 909u);
    TEST_ASSERT_EQUAL(SENSOR_OK, diag.active);

    sensor_diag_update(&diag, SHORT_MV, 910u);
    TEST_ASSERT_EQUAL(SENSOR_SHORT, diag.active);
}

/* REQ-014 */
static void test_recovers_after_2000_ms_and_keeps_dtc(void)
{
    confirm_short();

    sensor_diag_update(&diag, GOOD_MV, 1000u);
    sensor_diag_update(&diag, GOOD_MV, 2999u);
    TEST_ASSERT_EQUAL(SENSOR_SHORT, diag.active);

    sensor_diag_update(&diag, GOOD_MV, 3000u);
    TEST_ASSERT_EQUAL(SENSOR_OK, diag.active);
    TEST_ASSERT_EQUAL_HEX8(DTC_SENSOR_SHORT, diag.dtc);
}

static void test_second_fault_needs_its_own_confirmation(void)
{
    confirm_short();

    sensor_diag_update(&diag, OPEN_MV, 600u);
    sensor_diag_update(&diag, OPEN_MV, 1099u);
    TEST_ASSERT_EQUAL(SENSOR_SHORT, diag.active);

    sensor_diag_update(&diag, OPEN_MV, 1100u);
    TEST_ASSERT_EQUAL(SENSOR_OPEN, diag.active);
    TEST_ASSERT_EQUAL_HEX8(DTC_SENSOR_SHORT | DTC_SENSOR_OPEN, diag.dtc);
}

/* REQ-015 */
static void test_dtc_cannot_be_cleared_while_fault_is_active(void)
{
    confirm_short();

    TEST_ASSERT_FALSE(sensor_diag_clear(&diag));
    TEST_ASSERT_EQUAL_HEX8(DTC_SENSOR_SHORT, diag.dtc);
}

/* REQ-015 */
static void test_dtc_can_be_cleared_after_recovery(void)
{
    confirm_short();
    sensor_diag_update(&diag, GOOD_MV, 1000u);
    sensor_diag_update(&diag, GOOD_MV, 3000u);

    TEST_ASSERT_TRUE(sensor_diag_clear(&diag));
    TEST_ASSERT_EQUAL_HEX8(0u, diag.dtc);
}

static void test_confirmation_works_when_time_wraps_around(void)
{
    const uint32_t start = UINT32_MAX - 99u; /* 100 ms before the wrap */

    sensor_diag_update(&diag, SHORT_MV, start);
    sensor_diag_update(&diag, SHORT_MV, 399u);
    TEST_ASSERT_EQUAL(SENSOR_OK, diag.active);

    sensor_diag_update(&diag, SHORT_MV, 400u);
    TEST_ASSERT_EQUAL(SENSOR_SHORT, diag.active);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_classifies_voltage_at_thresholds);
    RUN_TEST(test_short_is_confirmed_after_500_ms);
    RUN_TEST(test_open_is_confirmed_after_500_ms);
    RUN_TEST(test_one_good_sample_restarts_confirmation);
    RUN_TEST(test_recovers_after_2000_ms_and_keeps_dtc);
    RUN_TEST(test_second_fault_needs_its_own_confirmation);
    RUN_TEST(test_dtc_cannot_be_cleared_while_fault_is_active);
    RUN_TEST(test_dtc_can_be_cleared_after_recovery);
    RUN_TEST(test_confirmation_works_when_time_wraps_around);
    return UNITY_END();
}
