#include "hal_fake.h"

#include "unity.h"

#define RX_QUEUE_SIZE 16u

uint32_t fake_time_ms;
uint16_t fake_sensor_mv;
bool fake_can_ok;
uint8_t fake_fan_duty;
hal_can_frame_t fake_can_last;
uint32_t fake_can_count;

static hal_can_frame_t rx_queue[RX_QUEUE_SIZE];
static uint32_t rx_count; /* frames put in the queue */
static uint32_t rx_next;  /* next frame to take out */

void hal_fake_reset(void)
{
    fake_time_ms = 0u;
    fake_sensor_mv = 0u;
    fake_can_ok = true;
    fake_fan_duty = 0u;
    fake_can_last = (hal_can_frame_t){0};
    fake_can_count = 0u;
    rx_count = 0u;
    rx_next = 0u;
}

void fake_can_receive(const hal_can_frame_t *frame)
{
    TEST_ASSERT_LESS_THAN_UINT32_MESSAGE(RX_QUEUE_SIZE, rx_count, "fake CAN queue is full");
    rx_queue[rx_count] = *frame;
    rx_count++;
}

uint32_t hal_time_ms(void)
{
    return fake_time_ms;
}

uint16_t hal_sensor_read_mv(void)
{
    return fake_sensor_mv;
}

void hal_fan_set_duty(uint8_t percent)
{
    fake_fan_duty = percent;
}

bool hal_can_send(const hal_can_frame_t *frame)
{
    if (!fake_can_ok) {
        return false;
    }
    fake_can_last = *frame;
    fake_can_count++;
    return true;
}

bool hal_can_receive(hal_can_frame_t *frame)
{
    if (rx_next == rx_count) {
        return false;
    }
    *frame = rx_queue[rx_next];
    rx_next++;
    return true;
}
