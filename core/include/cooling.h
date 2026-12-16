#ifndef COOLING_H
#define COOLING_H

#include <stdbool.h>
#include <stdint.h>

#include "cooling_state.h"

typedef struct {
    cooling_state_t state;
    int16_t temp_dc;     /* temperature in 0.1 degC, 1050 = 105.0 degC */
    bool temp_valid;     /* false: temp_dc must not be used */
    uint8_t fan_percent; /* 0..100 */
    uint8_t dtc;         /* DTC_SENSOR_... bits from sensor_diag.h */
} cooling_status_t;

/* Resets the module. Must be called before any other function. */
void cooling_init(void);

/* One control step: reads the sensor and sets the fan. Call every 10 ms. */
void cooling_update(void);

/* Returns a copy, so the caller cannot modify the module's data. */
cooling_status_t cooling_get_status(void);

/* REQ-015: returns false and keeps the codes while a fault is active. */
bool cooling_clear_dtc(void);

#endif
