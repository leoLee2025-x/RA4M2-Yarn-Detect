#ifndef OLED_DISPLAY_H
#define OLED_DISPLAY_H

#include <stdint.h>

void oled_display_init(void);
void oled_display_update(uint8_t broken_mask, uint8_t blocked_mask);

#endif
