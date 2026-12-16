#ifndef SENSOR_DIAG_H
#define SENSOR_DIAG_H

#include <stdbool.h>
#include <stdint.h>

/* Stored trouble codes, one bit each. */
#define DTC_SENSOR_SHORT 0x01u
#define DTC_SENSOR_OPEN  0x02u

typedef enum {
    SENSOR_OK,
    SENSOR_SHORT, /* shorted to ground */
    SENSOR_OPEN   /* broken wire */
} sensor_condition_t;

typedef struct {
    sensor_condition_t seen;   /* what the latest sample looked like */
    uint32_t seen_since_ms;    /* since when it has looked like this */
    sensor_condition_t active; /* confirmed condition */
    uint8_t dtc;               /* stays set after the sensor recovers */
} sensor_diag_t;

void sensor_diag_init(sensor_diag_t *diag);

/* Classifies a single sample, without any confirmation time. */
sensor_condition_t sensor_classify(uint16_t mv);

/* Call for every sample. */
void sensor_diag_update(sensor_diag_t *diag, uint16_t mv, uint32_t now_ms);

/* REQ-015: returns false and keeps the codes while a fault is active. */
bool sensor_diag_clear(sensor_diag_t *diag);

#endif
