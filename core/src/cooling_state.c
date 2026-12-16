#include "cooling_state.h"

/* Temperatures in 0.1 degC. Entering is higher than leaving: hysteresis. */
#define WARNING_ABOVE_DC  1050
#define WARNING_BELOW_DC  1000
#define OVERHEAT_ABOVE_DC 1150
#define OVERHEAT_BELOW_DC 1100

#define STATE_CONFIRM_MS 500u

/* The transition table: where the temperature points to from a given state. */
static cooling_state_t next_state(cooling_state_t state, int16_t temp_dc)
{
    cooling_state_t next = state;

    switch (state) {
    case COOLING_NORMAL:
        if (temp_dc > WARNING_ABOVE_DC) { /* REQ-030 */
            next = COOLING_WARNING;
        }
        break;

    case COOLING_WARNING:
        if (temp_dc > OVERHEAT_ABOVE_DC) { /* REQ-031 */
            next = COOLING_OVERHEAT;
        } else if (temp_dc < WARNING_BELOW_DC) { /* REQ-033 */
            next = COOLING_NORMAL;
        } else {
            /* stay in WARNING */
        }
        break;

    case COOLING_OVERHEAT:
        if (temp_dc < OVERHEAT_BELOW_DC) { /* REQ-032 */
            next = COOLING_WARNING;
        }
        break;

    case COOLING_SENSOR_FAULT:
    default:
        /* not controlled by temperature */
        break;
    }

    return next;
}

static void enter(cooling_state_machine_t *machine, cooling_state_t state)
{
    machine->state = state;
    machine->wanted = state;
}

void cooling_state_init(cooling_state_machine_t *machine)
{
    enter(machine, COOLING_NORMAL);
    machine->wanted_since_ms = 0u;
}

void cooling_state_update(cooling_state_machine_t *machine, int16_t temp_dc,
                          bool sensor_fault, uint32_t now_ms)
{
    if (sensor_fault) { /* REQ-013 */
        enter(machine, COOLING_SENSOR_FAULT);
        return;
    }

    if (machine->state == COOLING_SENSOR_FAULT) { /* REQ-014 */
        enter(machine, COOLING_NORMAL);
    }

    const cooling_state_t wanted = next_state(machine->state, temp_dc);

    if (wanted != machine->wanted) {
        machine->wanted = wanted;
        machine->wanted_since_ms = now_ms; /* restart the confirmation time */
    }

    if ((wanted != machine->state) &&
        ((now_ms - machine->wanted_since_ms) >= STATE_CONFIRM_MS)) {
        enter(machine, wanted);
    }
}
