#include "fan.h"

/* Temperatures in 0.1 degC. */
#define FAN_ON_ABOVE_DC  850
#define FAN_OFF_BELOW_DC 800
#define FAN_FULL_AT_DC   1050

#define FAN_MIN_PERCENT 20

void fan_init(fan_t *fan)
{
    fan->running = false;
}

uint8_t fan_update(fan_t *fan, int16_t temp_dc)
{
    if (temp_dc > FAN_ON_ABOVE_DC) {
        fan->running = true;
    } else if (temp_dc < FAN_OFF_BELOW_DC) {
        fan->running = false;
    } else {
        /* between the thresholds: keep the previous decision */
    }

    if (!fan->running) {
        return 0u;
    }

    if (temp_dc >= FAN_FULL_AT_DC) {
        return FAN_FULL_PERCENT;
    }

    /* 0 % at 85 degC, 100 % at 105 degC; negative below 85 degC */
    const int32_t percent =
        (((int32_t)temp_dc - FAN_ON_ABOVE_DC) * 100) / (FAN_FULL_AT_DC - FAN_ON_ABOVE_DC);

    return (uint8_t)((percent < FAN_MIN_PERCENT) ? FAN_MIN_PERCENT : percent);
}

uint8_t fan_force_full(fan_t *fan)
{
    fan->running = true;
    return FAN_FULL_PERCENT;
}
