#include "scenario.h"

#include <inttypes.h>
#include <stdlib.h>
#include <string.h>

#include "cooling_state.h"
#include "sensor_diag.h"

#define LINE_SIZE  128
#define MAX_WORDS  4u
#define SEPARATORS " \t\r\n"

/* 24 hours */
#define MAX_TIME_MS 86400000

typedef struct {
    const char *name;
    int32_t value;
} name_t;

static const name_t state_names[] = {
    {"NORMAL", COOLING_NORMAL},
    {"WARNING", COOLING_WARNING},
    {"OVERHEAT", COOLING_OVERHEAT},
    {"SENSOR_FAULT", COOLING_SENSOR_FAULT},
};

static const name_t sensor_names[] = {
    {"ok", SENSOR_OK},
    {"short", SENSOR_SHORT},
    {"open", SENSOR_OPEN},
};

#define COUNT_OF(array) (sizeof(array) / sizeof((array)[0]))

static bool find_name(const name_t *names, size_t count, const char *text, int32_t *value)
{
    for (size_t i = 0u; i < count; i++) {
        if (strcmp(names[i].name, text) == 0) {
            *value = names[i].value;
            return true;
        }
    }
    return false;
}

static bool parse_number(const char *text, long min, long max, int32_t *value)
{
    char *end = NULL;
    const long number = strtol(text, &end, 10);

    if ((end == text) || (*end != '\0') || (number < min) || (number > max)) {
        return false;
    }
    *value = (int32_t)number;
    return true;
}

/* words[0] is the time, already parsed */
static bool parse_event(char *const words[], size_t count, event_t *event)
{
    const char *const name = words[1];

    if ((count == 4u) && (strcmp(name, "temp") == 0)) {
        int32_t duration = 0;
        const bool ok = parse_number(words[2], -40, 160, &event->value) &&
                        parse_number(words[3], 0, MAX_TIME_MS, &duration);
        event->type = EVENT_TEMP;
        event->duration_ms = (uint32_t)duration;
        return ok;
    }
    if ((count == 3u) && (strcmp(name, "sensor") == 0)) {
        event->type = EVENT_SENSOR;
        return find_name(sensor_names, COUNT_OF(sensor_names), words[2], &event->value);
    }
    if ((count == 2u) && (strcmp(name, "clear") == 0)) {
        event->type = EVENT_CLEAR;
        return true;
    }
    if ((count == 2u) && (strcmp(name, "end") == 0)) {
        event->type = EVENT_END;
        return true;
    }
    if ((count == 4u) && (strcmp(name, "expect") == 0)) {
        if (strcmp(words[2], "state") == 0) {
            event->type = EVENT_EXPECT_STATE;
            return find_name(state_names, COUNT_OF(state_names), words[3], &event->value);
        }
        if (strcmp(words[2], "fan") == 0) {
            event->type = EVENT_EXPECT_FAN;
            return parse_number(words[3], 0, 100, &event->value);
        }
        if (strcmp(words[2], "dtc") == 0) {
            event->type = EVENT_EXPECT_DTC;
            return parse_number(words[3], 0, 3, &event->value);
        }
    }
    return false;
}

/* Returns the number of words; MAX_WORDS + 1 means too many. */
static size_t split(char *line, char *words[MAX_WORDS])
{
    size_t count = 0u;

    for (char *word = strtok(line, SEPARATORS); word != NULL; word = strtok(NULL, SEPARATORS)) {
        if (count == MAX_WORDS) {
            return MAX_WORDS + 1u;
        }
        words[count] = word;
        count++;
    }
    return count;
}

bool scenario_next(FILE *file, event_t *event)
{
    char line[LINE_SIZE];

    while (fgets(line, sizeof(line), file) != NULL) {
        char *words[MAX_WORDS] = {NULL};
        int32_t time_ms = 0;

        event->line++;
        if ((strchr(line, '\n') == NULL) && (feof(file) == 0)) {
            fprintf(stderr, "line %" PRIu32 ": too long\n", event->line);
            return false;
        }
        line[strcspn(line, "#")] = '\0'; /* cut off the comment */

        const size_t count = split(line, words);
        if (count == 0u) {
            continue;
        }
        if ((count < 2u) || (count > MAX_WORDS) ||
            !parse_number(words[0], 0, MAX_TIME_MS, &time_ms) ||
            !parse_event(words, count, event)) {
            fprintf(stderr, "line %" PRIu32 ": cannot understand this event\n", event->line);
            return false;
        }
        if ((uint32_t)time_ms < event->time_ms) {
            fprintf(stderr, "line %" PRIu32 ": time goes back\n", event->line);
            return false;
        }
        event->time_ms = (uint32_t)time_ms;
        return true;
    }

    fprintf(stderr, "the scenario has no \"end\"\n");
    return false;
}

const char *scenario_state_name(int32_t state)
{
    for (size_t i = 0u; i < COUNT_OF(state_names); i++) {
        if (state_names[i].value == state) {
            return state_names[i].name;
        }
    }
    return "?";
}
