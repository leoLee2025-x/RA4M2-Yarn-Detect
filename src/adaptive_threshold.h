#ifndef ADAPTIVE_THRESHOLD_H
#define ADAPTIVE_THRESHOLD_H

#include <stdint.h>
#include <stdbool.h>

/* 初始化自适应阈值模块 */
void adaptive_threshold_init(void);

/*
 * 学习正常状态下的滤波电压
 * can_learn = true  时才允许学习
 * can_learn = false 时不更新 baseline
 */
void adaptive_threshold_learn(uint16_t filtered_mv, bool can_learn);

/* 获取当前 baseline */
uint16_t adaptive_threshold_get_baseline_mv(void);

/* 获取当前断纱阈值 */
uint16_t adaptive_threshold_get_broken_threshold_mv(void);

/* 获取当前恢复阈值 */
uint16_t adaptive_threshold_get_recover_threshold_mv(void);

/* 自适应是否已经完成初始学习 */
bool adaptive_threshold_is_ready(void);

#endif
