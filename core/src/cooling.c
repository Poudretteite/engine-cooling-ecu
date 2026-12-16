#include "cooling.h"

static cooling_status_t status;

void cooling_init(void)
{
    status.state = COOLING_NORMAL;
    status.temp_dc = 0;
    status.fan_percent = 0u;
}

cooling_status_t cooling_get_status(void)
{
    return status;
}
