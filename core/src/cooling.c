#include "cooling.h"

#include "fan.h"
#include "hal.h"
#include "sensor_diag.h"
#include "temperature.h"

static temp_filter_t filter;
static sensor_diag_t diag;
static cooling_state_machine_t machine;
static fan_t fan;
static cooling_status_t status;

void cooling_init(void)
{
    temp_filter_init(&filter);
    sensor_diag_init(&diag);
    cooling_state_init(&machine);
    fan_init(&fan);

    status.state = machine.state;
    status.temp_dc = 0;
    status.temp_valid = false;
    status.dtc = 0u;

    /* REQ-022: the temperature is not known yet */
    status.fan_percent = fan_force_full(&fan);
    hal_fan_set_duty(status.fan_percent);
}

void cooling_update(void)
{
    const uint32_t now_ms = hal_time_ms();
    const uint16_t mv = hal_sensor_read_mv();

    /* 1. Can the sensor be trusted? */
    sensor_diag_update(&diag, mv, now_ms);
    const bool sensor_fault = (diag.active != SENSOR_OK);

    /* 2. What is the temperature? REQ-012: bad samples are skipped. */
    if (sensor_classify(mv) == SENSOR_OK) {
        temp_filter_add(&filter, temp_from_mv(mv));
    }
    status.temp_dc = temp_filter_get(&filter);
    status.temp_valid = temp_filter_is_ready(&filter) && !sensor_fault;

    /* 3. Which state? Without a temperature only a fault can change it. */
    if (status.temp_valid || sensor_fault) {
        cooling_state_update(&machine, status.temp_dc, sensor_fault, now_ms);
    }

    /* 4. How fast should the fan run? REQ-013, REQ-022, REQ-034 */
    if (!status.temp_valid || (machine.state == COOLING_OVERHEAT)) {
        status.fan_percent = fan_force_full(&fan);
    } else {
        status.fan_percent = fan_update(&fan, status.temp_dc);
    }
    hal_fan_set_duty(status.fan_percent);

    status.state = machine.state;
    status.dtc = diag.dtc;
}

cooling_status_t cooling_get_status(void)
{
    return status;
}

bool cooling_clear_dtc(void)
{
    const bool cleared = sensor_diag_clear(&diag);

    status.dtc = diag.dtc;
    return cleared;
}
