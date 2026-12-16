#ifndef COOLING_STATE_H
#define COOLING_STATE_H

#include <stdbool.h>
#include <stdint.h>

/* Fixed values: they are sent in the CAN status frame. */
typedef enum {
    COOLING_NORMAL = 0,
    COOLING_WARNING = 1,
    COOLING_OVERHEAT = 2,
    COOLING_SENSOR_FAULT = 3
} cooling_state_t;

typedef struct {
    cooling_state_t state;
    cooling_state_t wanted;   /* where the temperature points to */
    uint32_t wanted_since_ms; /* since when it points there */
} cooling_state_machine_t;

void cooling_state_init(cooling_state_machine_t *machine);

/*
 * Temperature changes are confirmed for 500 ms, one state at a time.
 * A sensor fault acts at once, because sensor_diag has already confirmed it.
 */
void cooling_state_update(cooling_state_machine_t *machine, int16_t temp_dc,
                          bool sensor_fault, uint32_t now_ms);

#endif
