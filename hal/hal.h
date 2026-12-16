#ifndef HAL_H
#define HAL_H

#include <stdbool.h>
#include <stdint.h>

/*
 * Everything the control logic needs from the hardware.
 * Implementations: tests/fakes (unit tests), sil (PC simulation), firmware (ESP32).
 */

typedef struct {
    uint16_t id;     /* 11-bit identifier */
    uint8_t len;     /* number of used bytes, 0..8 */
    uint8_t data[8];
} hal_can_frame_t;

/* Milliseconds since start. Wraps around after about 49 days. */
uint32_t hal_time_ms(void);

/* Voltage on the temperature sensor input, in millivolts. */
uint16_t hal_sensor_read_mv(void);

/* Fan power, 0..100 %. */
void hal_fan_set_duty(uint8_t percent);

/* Returns false if the frame could not be queued for sending. */
bool hal_can_send(const hal_can_frame_t *frame);

/* Takes the oldest received frame. Returns false if there is none. */
bool hal_can_receive(hal_can_frame_t *frame);

#endif
