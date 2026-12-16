#ifndef HAL_SIL_H
#define HAL_SIL_H

#include <stdbool.h>
#include <stdint.h>

#include "hal.h"

/* HAL for the PC simulation. These functions are the "outside world" side. */

/* Time is simulated, so a minute of driving takes a moment. */
void hal_sil_set_time(uint32_t now_ms);
void hal_sil_set_sensor_mv(uint16_t mv);
uint8_t hal_sil_get_fan(void);

/* Prints every sent frame in the candump -L format. */
void hal_sil_print_can(bool enabled);

/* The controller will receive this frame in its next step. */
void hal_sil_receive_can(const hal_can_frame_t *frame);

#endif
