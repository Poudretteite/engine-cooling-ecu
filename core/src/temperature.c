#include "temperature.h"

/* Linear sensor: 500 mV = -40.0 degC, 2500 mV = 160.0 degC. */
#define SENSOR_MIN_MV 500u
#define SENSOR_MAX_MV 2500u
/* 1 mV is exactly 0.1 degC, so the conversion is only a shift. */
#define SENSOR_OFFSET 900

int16_t temp_from_mv(uint16_t mv)
{
    uint16_t limited = mv;

    if (limited < SENSOR_MIN_MV) {
        limited = SENSOR_MIN_MV;
    } else if (limited > SENSOR_MAX_MV) {
        limited = SENSOR_MAX_MV;
    } else {
        /* already in range */
    }

    return (int16_t)((int32_t)limited - SENSOR_OFFSET);
}

void temp_filter_init(temp_filter_t *filter)
{
    *filter = (temp_filter_t){0};
}

void temp_filter_add(temp_filter_t *filter, int16_t temp_dc)
{
    filter->samples[filter->next] = temp_dc;
    filter->next = (uint8_t)((filter->next + 1u) % TEMP_FILTER_SIZE);

    if (filter->count < TEMP_FILTER_SIZE) {
        filter->count++;
    }
}

bool temp_filter_is_ready(const temp_filter_t *filter)
{
    return filter->count == TEMP_FILTER_SIZE;
}

int16_t temp_filter_get(const temp_filter_t *filter)
{
    int32_t sum = 0; /* 8 samples could overflow int16_t */

    if (filter->count == 0u) {
        return 0;
    }

    for (uint8_t i = 0u; i < filter->count; i++) {
        sum += filter->samples[i];
    }

    return (int16_t)(sum / (int32_t)filter->count);
}
