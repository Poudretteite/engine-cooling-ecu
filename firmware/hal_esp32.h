#ifndef HAL_ESP32_H
#define HAL_ESP32_H

#include "hal.h"

/* Sets up the peripherals. Must be called before any other hal function. */
void hal_esp32_init(void);

/* Both functions put the calling task to sleep until there is something to return. */
char hal_esp32_read_char(void);
hal_can_frame_t hal_esp32_next_sent_frame(void);

#endif
