#ifndef YARN_AI_H
#define YARN_AI_H

#include <stdint.h>

#define YARN_AI_WINDOW_SIZE    10
#define YARN_AI_CHANNEL_NUM    8

typedef enum
{
    YARN_AI_RESULT_NORMAL  = 0,
    YARN_AI_RESULT_BROKEN  = 1,
    YARN_AI_RESULT_BLOCKED = 2
} yarn_ai_result_t;

/*
 * 输入：
 * window_mv[10][8]
 *
 * 含义：
 * 10 行连续采样数据
 * 每行 8 路电压，单位 mV
 *
 * 返回：
 * 0 normal
 * 1 broken
 * 2 blocked
 */
yarn_ai_result_t yarn_ai_predict(const float window_mv[YARN_AI_WINDOW_SIZE][YARN_AI_CHANNEL_NUM]);

const char * yarn_ai_get_label_name(yarn_ai_result_t result);

#endif
