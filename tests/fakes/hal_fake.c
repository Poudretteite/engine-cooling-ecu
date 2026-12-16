#include "hal_fake.h"

uint32_t fake_time_ms;
uint16_t fake_sensor_mv;
bool fake_can_ok;
uint8_t fake_fan_duty;
hal_can_frame_t fake_can_last;
uint32_t fake_can_count;

void hal_fake_reset(void)
{
    fake_time_ms = 0u;
    fake_sensor_mv = 0u;
    fake_can_ok = true;
    fake_fan_duty = 0u;
    fake_can_last = (hal_can_frame_t){0};
    fake_can_count = 0u;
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
