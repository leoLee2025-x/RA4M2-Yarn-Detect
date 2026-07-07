#ifndef FILTER_H
#define FILTER_H

#include <stdint.h>

/* 初始化滤波器 */
void filter_init(void);

/* 输入原始电压 mV，返回滤波后的电压 mV */
uint16_t filter_update(uint16_t input_mv);

#endif
