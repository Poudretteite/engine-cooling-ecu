#include "hal_sil.h"

#include <inttypes.h>
#include <stdio.h>

static uint32_t time_ms;
static uint16_t sensor_mv;
static uint8_t fan_percent;
static bool print_can;
static hal_can_frame_t rx_frame;
static bool rx_waiting;

void hal_sil_set_time(uint32_t now_ms)
{
    time_ms = now_ms;
}

void hal_sil_set_sensor_mv(uint16_t mv)
{
    sensor_mv = mv;
}

uint8_t hal_sil_get_fan(void)
{
    return fan_percent;
}

void hal_sil_print_can(bool enabled)
{
    print_can = enabled;
}

void hal_sil_receive_can(const hal_can_frame_t *frame)
{
    rx_frame = *frame;
    rx_waiting = true;
}

uint32_t hal_time_ms(void)
{
    return time_ms;
}

uint16_t hal_sensor_read_mv(void)
{
    return sensor_mv;
}

void hal_fan_set_duty(uint8_t percent)
{
    fan_percent = percent;
}

bool hal_can_send(const hal_can_frame_t *frame)
{
    if (print_can) {
        /* (seconds.microseconds) interface id#data */
        printf("(%" PRIu32 ".%03" PRIu32 "000) can0 %03X#", time_ms / 1000u, time_ms % 1000u,
               (unsigned int)frame->id);
        for (uint8_t i = 0u; i < frame->len; i++) {
            printf("%02X", (unsigned int)frame->data[i]);
        }
        printf("\n");
    }
    return true;
}

bool hal_can_receive(hal_can_frame_t *frame)
{
    if (!rx_waiting) {
        return false;
    }
    *frame = rx_frame;
    rx_waiting = false;
    return true;
}
