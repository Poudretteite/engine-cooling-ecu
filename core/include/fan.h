#ifndef FAN_H
#define FAN_H

#include <stdbool.h>
#include <stdint.h>

#define FAN_FULL_PERCENT 100u

typedef struct {
    bool running; /* needed for hysteresis between 80 and 85 degC */
} fan_t;

void fan_init(fan_t *fan);

/* REQ-020, REQ-021: returns fan power 0..100 % for a temperature in 0.1 degC. */
uint8_t fan_update(fan_t *fan, int16_t temp_dc);

/* Fail-safe: full power regardless of temperature. */
uint8_t fan_force_full(fan_t *fan);

#endif
