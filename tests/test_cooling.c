/* Integration tests: all core modules together, on a fake HAL. */
#include "cooling.h"
#include "hal_fake.h"
#include "sensor_diag.h"
#include "unity.h"

#define STEP_MS 10u

#define SHORT_MV 0u
#define OPEN_MV  3300u

/* Sensor voltage for a temperature in whole degrees. */
#define DEG(c) ((uint16_t)(((c) * 10) + 900))

void setUp(void)
{
    hal_fake_reset();
    cooling_init();
}

void tearDown(void)
{
}

/* Runs the controller every 10 ms with a constant sensor voltage. */
static void run(uint16_t mv, uint32_t duration_ms)
{
    fake_sensor_mv = mv;
    for (uint32_t t = 0u; t < duration_ms; t += STEP_MS) {
        fake_time_ms += STEP_MS;
        cooling_update();
    }
}

static cooling_state_t state(void)
{
    return cooling_get_status().state;
}

/* REQ-022 */
static void test_fan_is_full_until_eight_samples(void)
{
    TEST_ASSERT_EQUAL_UINT8(100u, fake_fan_duty); /* already set by init */

    run(DEG(20), 70u); /* 7 samples */
    TEST_ASSERT_EQUAL_UINT8(100u, fake_fan_duty);
    TEST_ASSERT_FALSE(cooling_get_status().temp_valid);

    run(DEG(20), 10u); /* 8th sample */
    TEST_ASSERT_EQUAL_UINT8(0u, fake_fan_duty);
    TEST_ASSERT_TRUE(cooling_get_status().temp_valid);
    TEST_ASSERT_EQUAL_INT16(200, cooling_get_status().temp_dc);
}

static void test_fan_follows_temperature(void)
{
    run(DEG(95), 200u);
    TEST_ASSERT_EQUAL_UINT8(50u, fake_fan_duty);
    TEST_ASSERT_EQUAL_UINT8(50u, cooling_get_status().fan_percent);
    TEST_ASSERT_EQUAL(COOLING_NORMAL, state());
}

/* REQ-030 to REQ-033 */
static void test_engine_overheats_and_cools_down(void)
{
    run(DEG(90), 1000u);
    TEST_ASSERT_EQUAL(COOLING_NORMAL, state());

    run(DEG(108), 1000u);
    TEST_ASSERT_EQUAL(COOLING_WARNING, state());

    run(DEG(120), 1000u);
    TEST_ASSERT_EQUAL(COOLING_OVERHEAT, state());
    TEST_ASSERT_EQUAL_UINT8(100u, fake_fan_duty);

    run(DEG(105), 1000u);
    TEST_ASSERT_EQUAL(COOLING_WARNING, state());

    run(DEG(70), 1000u);
    TEST_ASSERT_EQUAL(COOLING_NORMAL, state());
    TEST_ASSERT_EQUAL_UINT8(0u, fake_fan_duty);
}

/* REQ-034: cold already, but leaving OVERHEAT is not confirmed yet */
static void test_fan_stays_full_until_overheat_ends(void)
{
    run(DEG(120), 1500u);
    TEST_ASSERT_EQUAL(COOLING_OVERHEAT, state());

    run(DEG(90), 300u);
    TEST_ASSERT_EQUAL(COOLING_OVERHEAT, state());
    TEST_ASSERT_EQUAL_INT16(900, cooling_get_status().temp_dc);
    TEST_ASSERT_EQUAL_UINT8(100u, fake_fan_duty);
}

/* REQ-012 */
static void test_bad_samples_do_not_change_temperature(void)
{
    run(DEG(95), 200u);

    run(SHORT_MV, 400u);
    TEST_ASSERT_EQUAL_INT16(950, cooling_get_status().temp_dc);
    TEST_ASSERT_TRUE(cooling_get_status().temp_valid);
    TEST_ASSERT_EQUAL_UINT8(50u, fake_fan_duty);
    TEST_ASSERT_EQUAL_HEX8(0u, cooling_get_status().dtc);
}

/* REQ-010, REQ-013 */
static void test_shorted_sensor_gives_full_fan(void)
{
    run(DEG(20), 200u);
    TEST_ASSERT_EQUAL_UINT8(0u, fake_fan_duty);

    run(SHORT_MV, 500u); /* first bad sample at 0 ms, last at 490 ms */
    TEST_ASSERT_EQUAL(COOLING_NORMAL, state());

    run(SHORT_MV, 10u);
    TEST_ASSERT_EQUAL(COOLING_SENSOR_FAULT, state());
    TEST_ASSERT_EQUAL_UINT8(100u, fake_fan_duty);
    TEST_ASSERT_FALSE(cooling_get_status().temp_valid);
    TEST_ASSERT_EQUAL_HEX8(DTC_SENSOR_SHORT, cooling_get_status().dtc);
}

/* REQ-011, REQ-013 */
static void test_sensor_disconnected_from_the_start(void)
{
    run(OPEN_MV, 600u);
    TEST_ASSERT_EQUAL(COOLING_SENSOR_FAULT, state());
    TEST_ASSERT_EQUAL_UINT8(100u, fake_fan_duty);
    TEST_ASSERT_EQUAL_HEX8(DTC_SENSOR_OPEN, cooling_get_status().dtc);
}

/* REQ-014, REQ-015 */
static void test_returns_to_work_after_sensor_repair(void)
{
    run(DEG(95), 200u);
    run(OPEN_MV, 600u);
    TEST_ASSERT_FALSE(cooling_clear_dtc());
    TEST_ASSERT_EQUAL_HEX8(DTC_SENSOR_OPEN, cooling_get_status().dtc);

    run(DEG(95), 1900u);
    TEST_ASSERT_EQUAL(COOLING_SENSOR_FAULT, state());
    TEST_ASSERT_EQUAL_UINT8(100u, fake_fan_duty);

    run(DEG(95), 200u);
    TEST_ASSERT_EQUAL(COOLING_NORMAL, state());
    TEST_ASSERT_EQUAL_UINT8(50u, fake_fan_duty);
    TEST_ASSERT_EQUAL_HEX8(DTC_SENSOR_OPEN, cooling_get_status().dtc);

    TEST_ASSERT_TRUE(cooling_clear_dtc());
    TEST_ASSERT_EQUAL_HEX8(0u, cooling_get_status().dtc);
}

static void test_init_resets_everything(void)
{
    run(DEG(120), 1500u);
    run(SHORT_MV, 600u);

    cooling_init();
    const cooling_status_t status = cooling_get_status();
    TEST_ASSERT_EQUAL(COOLING_NORMAL, status.state);
    TEST_ASSERT_FALSE(status.temp_valid);
    TEST_ASSERT_EQUAL_HEX8(0u, status.dtc);

    run(DEG(20), 70u); /* old samples must not count */
    TEST_ASSERT_FALSE(cooling_get_status().temp_valid);

    run(DEG(20), 10u);
    TEST_ASSERT_EQUAL(COOLING_NORMAL, state());
    TEST_ASSERT_EQUAL_INT16(200, cooling_get_status().temp_dc);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_fan_is_full_until_eight_samples);
    RUN_TEST(test_fan_follows_temperature);
    RUN_TEST(test_engine_overheats_and_cools_down);
    RUN_TEST(test_fan_stays_full_until_overheat_ends);
    RUN_TEST(test_bad_samples_do_not_change_temperature);
    RUN_TEST(test_shorted_sensor_gives_full_fan);
    RUN_TEST(test_sensor_disconnected_from_the_start);
    RUN_TEST(test_returns_to_work_after_sensor_repair);
    RUN_TEST(test_init_resets_everything);
    return UNITY_END();
}
