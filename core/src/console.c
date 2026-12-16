#include "console.h"

#include <stdio.h>
#include <string.h>

#include "cooling.h"
#include "sensor_diag.h"

static const char *state_name(cooling_state_t state)
{
    switch (state) {
    case COOLING_NORMAL:
        return "NORMAL";
    case COOLING_WARNING:
        return "WARNING";
    case COOLING_OVERHEAT:
        return "OVERHEAT";
    case COOLING_SENSOR_FAULT:
        return "SENSOR_FAULT";
    default:
        return "?";
    }
}

static void reply_status(char *reply, size_t size)
{
    const cooling_status_t status = cooling_get_status();
    char temp[16] = "---";

    if (status.temp_valid) {
        /* The sign is separate, because -5 / 10 is 0 and would lose it. */
        const char *const sign = (status.temp_dc < 0) ? "-" : "";
        const int value = (status.temp_dc < 0) ? -status.temp_dc : status.temp_dc;
        (void)snprintf(temp, sizeof(temp), "%s%d.%d", sign, value / 10, value % 10);
    }
    (void)snprintf(reply, size, "state %s, temp %s C, fan %u %%", state_name(status.state), temp,
                   (unsigned int)status.fan_percent);
}

static void reply_dtc(char *reply, size_t size)
{
    const uint8_t dtc = cooling_get_status().dtc;

    (void)snprintf(reply, size, "dtc%s%s%s", (dtc == 0u) ? " none" : "",
                   ((dtc & DTC_SENSOR_SHORT) != 0u) ? " SENSOR_SHORT" : "",
                   ((dtc & DTC_SENSOR_OPEN) != 0u) ? " SENSOR_OPEN" : "");
}

static void execute(const char *command, char *reply, size_t size)
{
    if (strcmp(command, "status") == 0) {
        reply_status(reply, size);
    } else if (strcmp(command, "dtc") == 0) {
        reply_dtc(reply, size);
    } else if (strcmp(command, "clear") == 0) {
        (void)snprintf(reply, size, "%s",
                       cooling_clear_dtc() ? "cleared" : "refused, the fault is still active");
    } else {
        (void)snprintf(reply, size, "unknown command, use: status, dtc, clear");
    }
}

void console_init(console_t *console)
{
    *console = (console_t){0};
}

bool console_input(console_t *console, char received, char *reply, size_t reply_size)
{
    if ((received != '\r') && (received != '\n')) {
        if (console->length < (CONSOLE_LINE_SIZE - 1u)) { /* 1 for the final '\0' */
            console->line[console->length] = received;
            console->length++;
        }
        return false;
    }

    /* End of line. After "\r\n" the second character ends an empty line. */
    const bool has_command = (console->length > 0u);

    if (has_command) {
        console->line[console->length] = '\0';
        execute(console->line, reply, reply_size);
    }
    console_init(console);
    return has_command;
}
