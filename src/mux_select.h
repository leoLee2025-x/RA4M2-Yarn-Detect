#ifndef MUX_SELECT_H
#define MUX_SELECT_H

#include <stdint.h>

/* 初始化多路复用器 */
void mux_select_init(void);

/* 选择 0~7 通道 */
void mux_select_channel(uint8_t channel);

#endif
