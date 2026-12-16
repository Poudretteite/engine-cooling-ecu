/* Checks that the skeleton builds, links and runs. To be replaced by Unity tests. */
#include <stdio.h>

#include "cooling.h"
#include "hal_fake.h"

static int failures;

static void check(bool ok, const char *what)
{
    printf("%s: %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) {
        failures++;
    }
}

int main(void)
{
    hal_fake_reset();
    cooling_init();

    cooling_status_t status = cooling_get_status();
    check(status.state == COOLING_NORMAL, "state is NORMAL after init");
    check(status.fan_percent == 0u, "fan is off after init");

    hal_fan_set_duty(40u);
    check(fake_fan_duty == 40u, "fake HAL records fan duty");

    const hal_can_frame_t frame = {.id = 0x200u, .len = 1u, .data = {7u}};
    check(hal_can_send(&frame), "fake HAL accepts a CAN frame");
    check((fake_can_count == 1u) && (fake_can_last.data[0] == 7u), "fake HAL records the CAN frame");

    return (failures == 0) ? 0 : 1;
}
