#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "hal_data.h"

/* =========================
 * GPIO 引脚配置
 * ========================= */

/* 报警器：P103 */
#define ALARM_PIN                  BSP_IO_PORT_01_PIN_03

/* 继电器：P104 */
#define MOTOR_RELAY_PIN            BSP_IO_PORT_01_PIN_04

/* 板载用户 LED：P111 */
#define YELLOW_LED_PIN             BSP_IO_PORT_01_PIN_11


/* =========================
 * GPIO 有效电平配置
 * ========================= */

/* 报警器：低电平触发 */
#define ALARM_ON_LEVEL             BSP_IO_LEVEL_LOW
#define ALARM_OFF_LEVEL            BSP_IO_LEVEL_HIGH

/* 继电器：高电平动作 */
#define MOTOR_ON_LEVEL             BSP_IO_LEVEL_HIGH
#define MOTOR_OFF_LEVEL            BSP_IO_LEVEL_LOW

/* 板载 LED：先按高电平亮配置 */
#define YELLOW_LED_ON_LEVEL        BSP_IO_LEVEL_HIGH
#define YELLOW_LED_OFF_LEVEL       BSP_IO_LEVEL_LOW


/* =========================
 * ADC 配置
 * ========================= */

/* RA4M2 12 位 ADC：0~4095 */
#define ADC_MAX_VALUE              4095U

/* ADC 参考电压：3.3V = 3300mV */
#define ADC_REF_MV                 3300U

/* P014 对应 AN012 */
#define SENSOR_ADC_CHANNEL         ADC_CHANNEL_12


/* =========================
 * 多路复用器配置：8路 4051
 * ========================= */

#define MUX_CHANNEL_NUM            8U

/* 地址线：S0/S1/S2 */
#define MUX_S0_PIN                 BSP_IO_PORT_00_PIN_01   /* P001 */
#define MUX_S1_PIN                 BSP_IO_PORT_00_PIN_02   /* P002 */
#define MUX_S2_PIN                 BSP_IO_PORT_04_PIN_02   /* P402 */

/* 切换通道后等待模拟信号稳定 */
#define MUX_SWITCH_DELAY_MS        5U


/* =========================
 * 断纱检测固定阈值
 * ========================= */

/*
 * 固定阈值：
 *
 * 电压 < 1.70V：判定断纱并报警
 * 电压 > 1.90V：恢复正常
 *
 * 注意：
 * 1.70V 和 1.90V 中间留了 0.20V 回差，
 * 可以防止电压在临界点附近反复报警/恢复。
 */
#define YARN_BROKEN_THRESHOLD_MV   1700U
#define YARN_RECOVER_THRESHOLD_MV  1900U

/*
 * 电压 > 3.15V：
 * 判定飞絮遮挡 / 传感器异常
 * 点亮板载 LED
 */
#define SENSOR_BLOCKED_THRESHOLD_MV  3150U


/* =========================
 * 滤波配置
 * ========================= */

/* 中值滤波窗口大小：3 个点 */
#define FILTER_MEDIAN_WINDOW_SIZE    3U

/* EMA 滤波系数：0.5 = 5 / 10 */
#define FILTER_EMA_ALPHA_NUM         5U
#define FILTER_EMA_ALPHA_DEN         10U


/* =========================
 * 自适应阈值配置
 * ========================= */

/*
 * 是否启用自适应阈值
 *
 * 0：关闭自适应阈值，使用固定阈值 1700mV / 1900mV
 * 1：启用自适应阈值，断纱阈值会根据 baseline 动态变化
 *
 * 当前为了现场调试稳定，先关闭自适应阈值。
 */
#define ADAPTIVE_THRESHOLD_ENABLE    0U

/* 连续学习多少个正常点后，认为自适应基准有效 */
#define ADAPTIVE_INIT_SAMPLE_COUNT   6U

/* baseline 慢速更新系数：1/16 */
#define ADAPTIVE_ALPHA_NUM           1U
#define ADAPTIVE_ALPHA_DEN           16U

/* 断纱阈值 = baseline - margin */
#define ADAPTIVE_BROKEN_MARGIN_MV    700U

/* 恢复阈值 = 断纱阈值 + hysteresis */
#define ADAPTIVE_HYSTERESIS_MV       250U

/* 只有电压在这个范围内，才允许作为“正常样本”学习 */
#define ADAPTIVE_LEARN_MIN_MV        1200U
#define ADAPTIVE_LEARN_MAX_MV        3050U

/* 自适应断纱阈值的限制范围，防止算得太离谱 */
#define ADAPTIVE_BROKEN_MIN_MV       600U
#define ADAPTIVE_BROKEN_MAX_MV       2200U

/*
 * 学习保护距离：
 * 只有 filtered 明显高于恢复阈值，才允许继续学习 baseline。
 */
#define ADAPTIVE_LEARN_GUARD_MV      200U


/* =========================
 * 通用延时
 * ========================= */

#define TEST_DELAY_MS                1000U

#endif
