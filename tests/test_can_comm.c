/* CAN frames, checked together with the real cooling logic on a fake HAL. */
#include "can_comm.h"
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
    can_comm_init();
}

void tearDown(void)
{
}

static void run(uint16_t mv, uint32_t duration_ms)
{
    fake_sensor_mv = mv;
    for (uint32_t t = 0u; t < duration_ms; t += STEP_MS) {
        fake_time_ms += STEP_MS;
        cooling_update();
        can_comm_update();
    }
}

static void receive(uint16_t id, uint8_t len, uint8_t first_byte)
{
    const hal_can_frame_t frame = {.id = id, .len = len, .data = {first_byte}};

    fake_can_receive(&frame);
}

/* Leaves a stored DTC and a working sensor. */
static void store_old_dtc(void)
{
    run(OPEN_MV, 600u);
    run(DEG(20), 2100u);
    TEST_ASSERT_EQUAL_HEX8(DTC_SENSOR_OPEN, cooling_get_status().dtc);
}

/* REQ-040 */
static void test_status_is_sent_every_100_ms(void)
{
    run(DEG(20), 90u);
    TEST_ASSERT_EQUAL_UINT32(0u, fake_can_count);

    run(DEG(20), 10u);
    TEST_ASSERT_EQUAL_UINT32(1u, fake_can_count);

    run(DEG(20), 90u);
    TEST_ASSERT_EQUAL_UINT32(1u, fake_can_count);

    run(DEG(20), 10u);
    TEST_ASSERT_EQUAL_UINT32(2u, fake_can_count);
}

static void test_late_call_does_not_shift_next_frames(void)
{
    fake_time_ms = 107u;
    can_comm_update();
    TEST_ASSERT_EQUAL_UINT32(1u, fake_can_count);

    fake_time_ms = 199u;
    can_comm_update();
    TEST_ASSERT_EQUAL_UINT32(1u, fake_can_count);

    fake_time_ms = 200u;
    can_comm_update();
    TEST_ASSERT_EQUAL_UINT32(2u, fake_can_count);
}

static void test_period_survives_timer_wrap(void)
{
    fake_time_ms = UINT32_MAX - 49u; /* 50 ms before the wrap */
    can_comm_init();

    run(DEG(20), 90u);
    TEST_ASSERT_EQUAL_UINT32(0u, fake_can_count);

    run(DEG(20), 10u);
    TEST_ASSERT_EQUAL_UINT32(1u, fake_can_count);
}

static void test_status_layout(void)
{
    /* 108.0 degC = 1080 = 0x0438, WARNING, fan 100 % */
    const uint8_t expected[8] = {1u, 0x04u, 0x38u, 100u, 0u, 9u, 0u, 0u};

    run(DEG(108), 1000u); /* 10 frames: counter 0..9 */
    TEST_ASSERT_EQUAL_HEX16(0x200u, fake_can_last.id);
    TEST_ASSERT_EQUAL_UINT8(6u, fake_can_last.len);
    TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, fake_can_last.data, 8);
}

static void test_negative_temperature(void)
{
    run(DEG(-10), 100u); /* -100 = 0xFF9C */
    TEST_ASSERT_EQUAL_HEX8(0xFFu, fake_can_last.data[1]);
    TEST_ASSERT_EQUAL_HEX8(0x9Cu, fake_can_last.data[2]);
}

static void test_sensor_fault_is_reported(void)
{
    const uint8_t expected[5] = {3u, 0x7Fu, 0xFFu, 100u, DTC_SENSOR_OPEN};

    run(DEG(20), 100u);
    run(OPEN_MV, 600u);
    TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, fake_can_last.data, 5);
}

static void test_alive_counter_goes_from_0_to_15(void)
{
    for (uint8_t i = 0u; i < 16u; i++) {
        run(DEG(20), 100u);
        TEST_ASSERT_EQUAL_UINT8(i, fake_can_last.data[5]);
    }
    run(DEG(20), 100u);
    TEST_ASSERT_EQUAL_UINT8(0u, fake_can_last.data[5]);
}

static void test_alive_counter_counts_only_sent_frames(void)
{
    run(DEG(20), 100u);
    TEST_ASSERT_EQUAL_UINT8(0u, fake_can_last.data[5]);

    fake_can_ok = false;
    run(DEG(20), 300u);
    TEST_ASSERT_EQUAL_UINT32(1u, fake_can_count);

    fake_can_ok = true;
    run(DEG(20), 100u);
    TEST_ASSERT_EQUAL_UINT32(2u, fake_can_count);
    TEST_ASSERT_EQUAL_UINT8(1u, fake_can_last.data[5]);
}

/* REQ-041 */
static void test_command_clears_dtc(void)
{
    store_old_dtc();

    receive(0x201u, 1u, 0x01u);
    run(DEG(20), 100u);
    TEST_ASSERT_EQUAL_HEX8(0u, cooling_get_status().dtc);
    TEST_ASSERT_EQUAL_HEX8(0u, fake_can_last.data[4]);
}

/* REQ-015, REQ-041 */
static void test_command_is_refused_during_fault(void)
{
    run(SHORT_MV, 600u);

    receive(0x201u, 1u, 0x01u);
    run(SHORT_MV, 100u);
    TEST_ASSERT_EQUAL_HEX8(DTC_SENSOR_SHORT, fake_can_last.data[4]);
}

static void test_other_frames_are_ignored(void)
{
    store_old_dtc();

    receive(0x202u, 1u, 0x01u); /* wrong ID */
    receive(0x201u, 1u, 0x02u); /* unknown command */
    receive(0x201u, 0u, 0x01u); /* empty frame: data[0] is not valid */
    run(DEG(20), 10u);
    TEST_ASSERT_EQUAL_HEX8(DTC_SENSOR_OPEN, cooling_get_status().dtc);
}

static void test_received_frames_are_limited_per_update(void)
{
    store_old_dtc();

    for (uint32_t i = 0u; i < 8u; i++) {
        receive(0x123u, 8u, 0u);
    }
    receive(0x201u, 1u, 0x01u); /* 9th frame */

    run(DEG(20), 10u);
    TEST_ASSERT_EQUAL_HEX8(DTC_SENSOR_OPEN, cooling_get_status().dtc);

    run(DEG(20), 10u);
    TEST_ASSERT_EQUAL_HEX8(0u, cooling_get_status().dtc);
}

static void test_init_restarts_counter(void)
{
    run(DEG(20), 300u);

    can_comm_init();
    run(DEG(20), 100u);
    TEST_ASSERT_EQUAL_UINT8(0u, fake_can_last.data[5]);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_status_is_sent_every_100_ms);
    RUN_TEST(test_late_call_does_not_shift_next_frames);
    RUN_TEST(test_period_survives_timer_wrap);
    RUN_TEST(test_status_layout);
    RUN_TEST(test_negative_temperature);
    RUN_TEST(test_sensor_fault_is_reported);
    RUN_TEST(test_alive_counter_goes_from_0_to_15);
    RUN_TEST(test_alive_counter_counts_only_sent_frames);
    RUN_TEST(test_command_clears_dtc);
    RUN_TEST(test_command_is_refused_during_fault);
    RUN_TEST(test_other_frames_are_ignored);
    RUN_TEST(test_received_frames_are_limited_per_update);
    RUN_TEST(test_init_restarts_counter);
    return UNITY_END();
}
