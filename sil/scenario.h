#ifndef SCENARIO_H
#define SCENARIO_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/*
 * Scenario file: one event per line, "#" starts a comment.
 *
 *   <time_ms> temp <degC> <over_ms>       engine reaches degC after over_ms
 *   <time_ms> sensor ok|short|open        wiring condition
 *   <time_ms> clear                       CAN command: clear trouble codes
 *   <time_ms> expect state <name>         NORMAL, WARNING, OVERHEAT, SENSOR_FAULT
 *   <time_ms> expect fan <percent>
 *   <time_ms> expect dtc <bits>           0 none, 1 short, 2 open, 3 both
 *   <time_ms> end
 */

typedef enum {
    EVENT_TEMP,
    EVENT_SENSOR,
    EVENT_CLEAR,
    EVENT_EXPECT_STATE,
    EVENT_EXPECT_FAN,
    EVENT_EXPECT_DTC,
    EVENT_END
} event_type_t;

typedef struct {
    uint32_t time_ms;
    event_type_t type;
    int32_t value;        /* degC, sensor_condition_t, cooling_state_t, percent or DTC bits */
    uint32_t duration_ms; /* EVENT_TEMP only */
    uint32_t line;        /* for messages */
} event_t;

/*
 * Reads the next event. Start with a zeroed event and pass the same one every
 * time. Returns false and prints the reason if the file is wrong.
 */
bool scenario_next(FILE *file, event_t *event);

/* cooling_state_t as text */
const char *scenario_state_name(int32_t state);

#endif
