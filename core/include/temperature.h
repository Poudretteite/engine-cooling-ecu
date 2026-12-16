#ifndef TEMPERATURE_H
#define TEMPERATURE_H

#include <stdbool.h>
#include <stdint.h>

#define TEMP_FILTER_SIZE 8u

/* Moving average of the last TEMP_FILTER_SIZE samples. */
typedef struct {
    int16_t samples[TEMP_FILTER_SIZE];
    uint8_t next;  /* where the next sample goes */
    uint8_t count; /* how many samples are stored */
} temp_filter_t;

/* REQ-002: converts sensor voltage to temperature in 0.1 degC. */
int16_t temp_from_mv(uint16_t mv);

void temp_filter_init(temp_filter_t *filter);

/* Once the filter is full, the new sample replaces the oldest one. */
void temp_filter_add(temp_filter_t *filter, int16_t temp_dc);

/* True once the filter is full, so the average can be trusted. */
bool temp_filter_is_ready(const temp_filter_t *filter);

/* REQ-003: average in 0.1 degC. Returns 0 if there are no samples yet. */
int16_t temp_filter_get(const temp_filter_t *filter);

#endif
