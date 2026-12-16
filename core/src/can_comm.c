#include "can_comm.h"

#include <stdbool.h>
#include <stdint.h>

#include "cooling.h"
#include "hal.h"

#define STATUS_ID        0x200u
#define STATUS_LEN       6u
#define STATUS_PERIOD_MS 100u

#define COMMAND_ID        0x201u
#define COMMAND_CLEAR_DTC 0x01u

#define TEMP_NOT_AVAILABLE 0x7FFFu
#define ALIVE_COUNTER_MASK 0x0Fu /* 4 bits: 0..15 */

/* A flooded bus must not block the control loop. */
#define MAX_RX_PER_UPDATE 8u

static uint32_t last_status_ms;
static uint8_t alive_counter;

/* REQ-041 */
static void handle_command(const hal_can_frame_t *frame)
{
    if ((frame->id == COMMAND_ID) && (frame->len >= 1u) &&
        (frame->data[0] == COMMAND_CLEAR_DTC)) {
        /* A refusal (REQ-015) is visible in the DTC byte of the next status. */
        (void)cooling_clear_dtc();
    }
}

static hal_can_frame_t build_status(void)
{
    const cooling_status_t status = cooling_get_status();
    const uint16_t temp = status.temp_valid ? (uint16_t)status.temp_dc : TEMP_NOT_AVAILABLE;
    hal_can_frame_t frame = {0};

    frame.id = STATUS_ID;
    frame.len = STATUS_LEN;
    frame.data[0] = (uint8_t)status.state;
    frame.data[1] = (uint8_t)(temp >> 8); /* high byte first */
    frame.data[2] = (uint8_t)(temp & 0xFFu);
    frame.data[3] = status.fan_percent;
    frame.data[4] = status.dtc;
    frame.data[5] = alive_counter;
    return frame;
}

void can_comm_init(void)
{
    last_status_ms = hal_time_ms();
    alive_counter = 0u;
}

void can_comm_update(void)
{
    hal_can_frame_t received;

    for (uint32_t i = 0u; (i < MAX_RX_PER_UPDATE) && hal_can_receive(&received); i++) {
        handle_command(&received);
    }

    /* REQ-040 */
    if ((hal_time_ms() - last_status_ms) >= STATUS_PERIOD_MS) {
        /* Not "= now": a late call would then shift all following frames. */
        last_status_ms += STATUS_PERIOD_MS;

        const hal_can_frame_t status = build_status();
        if (hal_can_send(&status)) {
            alive_counter = (uint8_t)((alive_counter + 1u) & ALIVE_COUNTER_MASK);
        }
    }
}
