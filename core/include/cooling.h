#ifndef COOLING_H
#define COOLING_H

#include <stdint.h>

typedef enum {
    COOLING_NORMAL = 0,
    COOLING_WARNING = 1,
    COOLING_OVERHEAT = 2,
    COOLING_SENSOR_FAULT = 3
} cooling_state_t;

typedef struct {
    cooling_state_t state;
    int16_t temp_dc;     /* temperature in 0.1 degC, 1050 = 105.0 degC */
    uint8_t fan_percent; /* 0..100 */
} cooling_status_t;

/* Resets the module. Must be called before any other function. */
void cooling_init(void);

/* Returns a copy, so the caller cannot modify the module's data. */
cooling_status_t cooling_get_status(void);

#endif
