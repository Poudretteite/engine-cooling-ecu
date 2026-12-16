# Portable control logic. Knows the hardware only through hal/hal.h.
add_library(core STATIC
    src/cooling.c
)
target_include_directories(core PUBLIC include ${PROJECT_SOURCE_DIR}/hal)
