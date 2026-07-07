#ifndef SENSOR_ADC_H
#define SENSOR_ADC_H

#include "hal_data.h"
#include <stdint.h>

/* ADC 初始化 */
fsp_err_t sensor_adc_init(void);

/* 读取 ADC 原始值：0~4095 */
fsp_err_t sensor_adc_read_raw(uint16_t *p_raw);

/* ADC 原始值换算成毫伏 mV */
uint16_t sensor_adc_raw_to_mv(uint16_t raw);

/* 一次性读取：原始值 + 电压 mV */
fsp_err_t sensor_adc_read_mv(uint16_t *p_mv, uint16_t *p_raw);

#endif
