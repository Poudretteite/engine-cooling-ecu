/*
 * Engine Cooling ECU on ESP32: three FreeRTOS tasks around the portable core.
 *
 *   control  every 10 ms  sensor, state machine, fan, CAN
 *   can_log  on a frame   prints sent CAN frames
 *   console  on a key     status / dtc / clear over UART
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "can_comm.h"
#include "console.h"
#include "cooling.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "hal_esp32.h"

#define CONTROL_PERIOD pdMS_TO_TICKS(10) /* REQ-001 */
_Static_assert(CONTROL_PERIOD > 0, "FreeRTOS tick is too slow for a 10 ms period");

/* A higher number wins: printing must never delay the control loop. */
#define CONTROL_PRIORITY 5
#define CAN_LOG_PRIORITY 2
#define CONSOLE_PRIORITY 1

#define STACK_BYTES 4096

#define ALIVE_COUNTER_BYTE 5u

/* The core is used by two tasks and knows nothing about FreeRTOS. */
static SemaphoreHandle_t core_mutex;

static void control_task(void *arg)
{
    TickType_t last_wake = xTaskGetTickCount();

    (void)arg;
    for (;;) {
        (void)xSemaphoreTake(core_mutex, portMAX_DELAY);
        cooling_update();
        can_comm_update();
        (void)xSemaphoreGive(core_mutex);

        vTaskDelayUntil(&last_wake, CONTROL_PERIOD);
    }
}

/* Frames are sent every 100 ms, but printed only if something besides the alive counter changed. */
static void can_log_task(void *arg)
{
    hal_can_frame_t printed = {0};

    (void)arg;
    for (;;) {
        const hal_can_frame_t frame = hal_esp32_next_sent_frame();

        printed.data[ALIVE_COUNTER_BYTE] = frame.data[ALIVE_COUNTER_BYTE];
        if ((frame.id != printed.id) ||
            (memcmp(frame.data, printed.data, sizeof(frame.data)) != 0)) {
            printf("can0 %03X#", (unsigned int)frame.id);
            for (uint8_t i = 0u; i < frame.len; i++) {
                printf("%02X", (unsigned int)frame.data[i]);
            }
            printf("\n");
            printed = frame;
        }
    }
}

static void console_task(void *arg)
{
    console_t console;
    char reply[CONSOLE_REPLY_SIZE];

    (void)arg;
    console_init(&console);
    for (;;) {
        const char received = hal_esp32_read_char(); /* waits without the mutex */

        (void)xSemaphoreTake(core_mutex, portMAX_DELAY);
        const bool ready = console_input(&console, received, reply, sizeof(reply));
        (void)xSemaphoreGive(core_mutex);

        if (ready) {
            printf("%s\n", reply);
        }
    }
}

void app_main(void)
{
    hal_esp32_init();
    cooling_init();
    can_comm_init();

    core_mutex = xSemaphoreCreateMutex();
    configASSERT(core_mutex != NULL);

    printf("Engine Cooling ECU ready. Commands: status, dtc, clear\n");

    BaseType_t created =
        xTaskCreate(control_task, "control", STACK_BYTES, NULL, CONTROL_PRIORITY, NULL);
    configASSERT(created == pdPASS);
    created = xTaskCreate(can_log_task, "can_log", STACK_BYTES, NULL, CAN_LOG_PRIORITY, NULL);
    configASSERT(created == pdPASS);
    created = xTaskCreate(console_task, "console", STACK_BYTES, NULL, CONSOLE_PRIORITY, NULL);
    configASSERT(created == pdPASS);
}
