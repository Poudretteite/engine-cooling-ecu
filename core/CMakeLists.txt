# Portable control logic. Knows the hardware only through hal/hal.h.
add_library(core STATIC
    src/can_comm.c
    src/console.c
    src/cooling.c
    src/cooling_state.c
    src/fan.c
    src/sensor_diag.c
    src/temperature.c
)
target_include_directories(core PUBLIC include ${PROJECT_SOURCE_DIR}/hal)
