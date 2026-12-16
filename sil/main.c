/*
 * Software-in-the-loop simulation: runs the real control logic on a PC
 * against a scenario file and checks the "expect" lines.
 *
 * Usage: sil <scenario file> [can]
 *   can - print CAN frames (candump -L format) instead of the timeline
 *
 * Exit code: 0 all expectations met, 1 some failed, 2 wrong usage or file.
 */
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "can_comm.h"
#include "cooling.h"
#include "hal_sil.h"
#include "scenario.h"
#include "sensor_diag.h"

#define STEP_MS  10u /* REQ-001 */
#define PRINT_MS 1000u

#define SHORT_MV 0u
#define OPEN_MV  3300u

/* Simulated engine and its sensor. Temperatures in 0.1 degC. */
typedef struct {
    int32_t from_dc;
    int32_t to_dc;
    uint32_t start_ms;
    uint32_t duration_ms;
    int32_t wiring; /* sensor_condition_t */
} engine_t;

static int32_t engine_temp(const engine_t *engine, uint32_t now_ms)
{
    const uint32_t elapsed = now_ms - engine->start_ms;

    if (elapsed >= engine->duration_ms) {
        return engine->to_dc;
    }
    const int64_t change = (int64_t)engine->to_dc - engine->from_dc;
    return engine->from_dc + (int32_t)((change * elapsed) / engine->duration_ms);
}

static uint16_t sensor_voltage(const engine_t *engine, uint32_t now_ms)
{
    if (engine->wiring == SENSOR_SHORT) {
        return SHORT_MV;
    }
    if (engine->wiring == SENSOR_OPEN) {
        return OPEN_MV;
    }
    /* 500 mV = -40 degC, 10 mV per degC */
    return (uint16_t)(engine_temp(engine, now_ms) + 900);
}

static bool check(const event_t *event, const char *what, int32_t actual)
{
    if (actual == event->value) {
        return true;
    }
    if (event->type == EVENT_EXPECT_STATE) {
        fprintf(stderr, "FAIL line %" PRIu32 " at %" PRIu32 " ms: %s is %s, expected %s\n",
                event->line, event->time_ms, what, scenario_state_name(actual),
                scenario_state_name(event->value));
    } else {
        fprintf(stderr, "FAIL line %" PRIu32 " at %" PRIu32 " ms: %s is %" PRId32
                ", expected %" PRId32 "\n",
                event->line, event->time_ms, what, actual, event->value);
    }
    return false;
}

/* Returns false if an expectation is not met. */
static bool apply_event(const event_t *event, engine_t *engine, uint32_t now_ms)
{
    const cooling_status_t status = cooling_get_status();

    switch (event->type) {
    case EVENT_TEMP:
        engine->from_dc = engine_temp(engine, now_ms);
        engine->to_dc = event->value * 10;
        engine->start_ms = now_ms;
        engine->duration_ms = event->duration_ms;
        return true;
    case EVENT_SENSOR:
        engine->wiring = event->value;
        return true;
    case EVENT_CLEAR: {
        const hal_can_frame_t frame = {.id = 0x201u, .len = 1u, .data = {0x01u}};
        hal_sil_receive_can(&frame);
        return true;
    }
    case EVENT_EXPECT_STATE:
        return check(event, "state", (int32_t)status.state);
    case EVENT_EXPECT_FAN:
        return check(event, "fan", hal_sil_get_fan());
    case EVENT_EXPECT_DTC:
        return check(event, "dtc", status.dtc);
    case EVENT_END:
    default:
        return true;
    }
}

static void print_timeline(uint32_t now_ms, const engine_t *engine)
{
    const cooling_status_t status = cooling_get_status();
    char measured[16] = "---";

    if (status.temp_valid) {
        (void)snprintf(measured, sizeof(measured), "%.1f", status.temp_dc / 10.0);
    }
    printf("%7.2f  %6.1f  %8s  %-12s  %3u  0x%02X\n", now_ms / 1000.0,
           engine_temp(engine, now_ms) / 10.0, measured, scenario_state_name((int32_t)status.state),
           (unsigned int)hal_sil_get_fan(), (unsigned int)status.dtc);
}

static int run(FILE *file, bool can_only)
{
    engine_t engine = {.from_dc = 200, .to_dc = 200, .wiring = SENSOR_OK};
    event_t event = {0};
    cooling_status_t last = {0};
    uint32_t failed = 0u;

    hal_sil_print_can(can_only);
    cooling_init();
    can_comm_init();

    if (!can_only) {
        printf("%7s  %6s  %8s  %-12s  %3s  %s\n", "time s", "engine", "measured", "state", "fan",
               "DTC");
    }
    if (!scenario_next(file, &event)) {
        return 2;
    }

    for (uint32_t now_ms = 0u;; now_ms += STEP_MS) {
        /* Expectations see the result of the previous step. */
        while (event.time_ms <= now_ms) {
            if (!apply_event(&event, &engine, now_ms)) {
                failed++;
            }
            if (event.type == EVENT_END) {
                return (failed == 0u) ? 0 : 1;
            }
            if (!scenario_next(file, &event)) {
                return 2;
            }
        }

        hal_sil_set_time(now_ms);
        hal_sil_set_sensor_mv(sensor_voltage(&engine, now_ms));
        cooling_update();
        can_comm_update();

        const cooling_status_t status = cooling_get_status();
        const bool changed = (status.state != last.state) || (status.dtc != last.dtc);
        if (!can_only && (changed || ((now_ms % PRINT_MS) == 0u))) {
            print_timeline(now_ms, &engine);
        }
        last = status;
    }
}

int main(int argc, char *argv[])
{
    const bool can_only = (argc == 3) && (strcmp(argv[2], "can") == 0);

    /* Keeps the timeline and the messages from stderr in order. */
    (void)setvbuf(stdout, NULL, _IOLBF, BUFSIZ);

    if ((argc != 2) && !can_only) {
        fprintf(stderr, "Usage: sil <scenario file> [can]\n");
        return 2;
    }

    FILE *const file = fopen(argv[1], "r");
    if (file == NULL) {
        perror(argv[1]);
        return 2;
    }

    const int result = run(file, can_only);
    (void)fclose(file);

    if (result == 0) {
        fprintf(stderr, "PASS\n");
    }
    return result;
}
