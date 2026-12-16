#include "sensor_diag.h"

#define SHORT_BELOW_MV   200u
#define OPEN_ABOVE_MV    3000u
#define FAULT_CONFIRM_MS 500u
#define RECOVERY_MS      2000u

void sensor_diag_init(sensor_diag_t *diag)
{
    diag->seen = SENSOR_OK;
    diag->seen_since_ms = 0u;
    diag->active = SENSOR_OK;
    diag->dtc = 0u;
}

sensor_condition_t sensor_classify(uint16_t mv)
{
    sensor_condition_t result = SENSOR_OK;

    if (mv < SHORT_BELOW_MV) {
        result = SENSOR_SHORT;
    } else if (mv > OPEN_ABOVE_MV) {
        result = SENSOR_OPEN;
    } else {
        /* valid signal */
    }

    return result;
}

void sensor_diag_update(sensor_diag_t *diag, uint16_t mv, uint32_t now_ms)
{
    const sensor_condition_t now_seen = sensor_classify(mv);

    if (now_seen != diag->seen) {
        diag->seen = now_seen;
        diag->seen_since_ms = now_ms; /* restart the confirmation time */
    }

    /* Unsigned subtraction stays correct when the time counter wraps around. */
    const uint32_t lasted_ms = now_ms - diag->seen_since_ms;

    switch (diag->seen) {
    case SENSOR_SHORT:
        if (lasted_ms >= FAULT_CONFIRM_MS) { /* REQ-010 */
            diag->active = SENSOR_SHORT;
            diag->dtc |= DTC_SENSOR_SHORT;
        }
        break;

    case SENSOR_OPEN:
        if (lasted_ms >= FAULT_CONFIRM_MS) { /* REQ-011 */
            diag->active = SENSOR_OPEN;
            diag->dtc |= DTC_SENSOR_OPEN;
        }
        break;

    case SENSOR_OK:
    default:
        if (lasted_ms >= RECOVERY_MS) { /* REQ-014 */
            diag->active = SENSOR_OK;
        }
        break;
    }
}

bool sensor_diag_clear(sensor_diag_t *diag)
{
    if (diag->active != SENSOR_OK) {
        return false;
    }

    diag->dtc = 0u;
    return true;
}
