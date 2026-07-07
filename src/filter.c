#include "filter.h"
#include "app_config.h"

#include <stdbool.h>
#include <stdint.h>

/* 保存最近几个采样点 */
static uint16_t g_median_buffer[FILTER_MEDIAN_WINDOW_SIZE] = {0};

/* 当前写入位置 */
static uint8_t g_buffer_index = 0;

/* 当前已经存入的数据数量 */
static uint8_t g_buffer_count = 0;

/* EMA 滤波值 */
static uint16_t g_ema_value = 0;

/* EMA 是否已经初始化 */
static bool g_ema_initialized = false;

/* 计算中值 */
static uint16_t filter_get_median(void)
{
    uint16_t temp[FILTER_MEDIAN_WINDOW_SIZE];

    for (uint8_t i = 0; i < g_buffer_count; i++)
    {
        temp[i] = g_median_buffer[i];
    }

    /* 简单排序 */
    for (uint8_t i = 0; i < g_buffer_count; i++)
    {
        for (uint8_t j = 0; j + 1 < g_buffer_count - i; j++)
        {
            if (temp[j] > temp[j + 1])
            {
                uint16_t t = temp[j];
                temp[j] = temp[j + 1];
                temp[j + 1] = t;
            }
        }
    }

    return temp[g_buffer_count / 2];
}

void filter_init(void)
{
    for (uint8_t i = 0; i < FILTER_MEDIAN_WINDOW_SIZE; i++)
    {
        g_median_buffer[i] = 0;
    }

    g_buffer_index = 0;
    g_buffer_count = 0;

    g_ema_value = 0;
    g_ema_initialized = false;
}

uint16_t filter_update(uint16_t input_mv)
{
    /* 1. 写入最新采样值 */
    g_median_buffer[g_buffer_index] = input_mv;

    g_buffer_index++;
    if (g_buffer_index >= FILTER_MEDIAN_WINDOW_SIZE)
    {
        g_buffer_index = 0;
    }

    if (g_buffer_count < FILTER_MEDIAN_WINDOW_SIZE)
    {
        g_buffer_count++;
    }

    /* 2. 中值滤波：去掉突发异常点 */
    uint16_t median_mv = filter_get_median();

    /* 3. EMA 滤波：平滑电压变化 */
    if (false == g_ema_initialized)
    {
        g_ema_value = median_mv;
        g_ema_initialized = true;
    }
    else
    {
        uint32_t new_value = 0;

        new_value =
            ((uint32_t)FILTER_EMA_ALPHA_NUM * median_mv) +
            ((uint32_t)(FILTER_EMA_ALPHA_DEN - FILTER_EMA_ALPHA_NUM) * g_ema_value);

        new_value = new_value / FILTER_EMA_ALPHA_DEN;

        g_ema_value = (uint16_t)new_value;
    }

    return g_ema_value;
}
