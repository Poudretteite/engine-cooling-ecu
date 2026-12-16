#ifndef HAL_FAKE_H
#define HAL_FAKE_H

#include "hal.h"

/* Inputs: set by a test, read by the logic. */
extern uint32_t fake_time_ms;
extern uint16_t fake_sensor_mv;
extern bool fake_can_ok;

/* Puts a frame in the receive queue, as if it came from the bus. */
void fake_can_receive(const hal_can_frame_t *frame);

/* Outputs: set by the logic, checked by a test. */
extern uint8_t fake_fan_duty;
extern hal_can_frame_t fake_can_last;
extern uint32_t fake_can_count;

/* Restores default values. Call before every test. */
void hal_fake_reset(void);

#endif
