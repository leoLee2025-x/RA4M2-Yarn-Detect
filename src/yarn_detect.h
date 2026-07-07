#ifndef YARN_DETECT_H
#define YARN_DETECT_H

#include <stdint.h>
#include <stdbool.h>

/* 单路纱线状态 */
typedef enum
{
    YARN_STATE_NORMAL = 0,
    YARN_STATE_BROKEN,
    YARN_STATE_BLOCKED
} yarn_state_t;

/* 单路通道信息，用于串口/OLED/WiFi 显示 */
typedef struct
{
    uint16_t input_mv;
    uint16_t filtered_mv;

    uint16_t baseline_mv;
    uint16_t broken_threshold_mv;
    uint16_t recover_threshold_mv;

    bool ai_ready;
    yarn_state_t state;
} yarn_channel_info_t;

/* 初始化 8 路断纱检测模块 */
void yarn_detect_init(void);

/* 更新指定通道的检测状态 */
yarn_state_t yarn_detect_update(uint8_t channel, uint16_t input_mv);

/* 获取指定通道当前信息 */
void yarn_detect_get_info(uint8_t channel, yarn_channel_info_t * p_info);

/* 状态转字符串 */
const char * yarn_detect_state_string(yarn_state_t state);

#endif
