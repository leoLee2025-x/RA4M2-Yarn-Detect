#include "adaptive_threshold.h"
#include "app_config.h"

#include <stdint.h>
#include <stdbool.h>

static uint16_t g_baseline_mv = 0;
static uint8_t g_learn_count = 0;
static bool g_ready = false;

static uint16_t clamp_u16(uint16_t value, uint16_t min_value, uint16_t max_value)
{
    if (value < min_value)
    {
        return min_value;
    }

    if (value > max_value)
    {
        return max_value;
    }

    return value;
}

void adaptive_threshold_init(void)
{
    g_baseline_mv = 0;
    g_learn_count = 0;
    g_ready = false;
}

void adaptive_threshold_learn(uint16_t filtered_mv, bool can_learn)
{
#if ADAPTIVE_THRESHOLD_ENABLE

    if (false == can_learn)
    {
        return;
    }

    /*
     * 只有明显属于正常范围的电压才允许学习。
     * 太低可能是断纱，太高可能是飞絮遮挡。
     */
    if ((filtered_mv < ADAPTIVE_LEARN_MIN_MV) ||
        (filtered_mv > ADAPTIVE_LEARN_MAX_MV))
    {
        return;
    }

    /*
     * 初始学习阶段：
     * 用多个正常样本求一个初始 baseline。
     */
    if (false == g_ready)
    {
        if (0U == g_learn_count)
        {
            g_baseline_mv = filtered_mv;
        }
        else
        {
            uint32_t sum = 0;

            sum = ((uint32_t)g_baseline_mv * g_learn_count) + filtered_mv;
            g_baseline_mv = (uint16_t)(sum / (g_learn_count + 1U));
        }

        g_learn_count++;

        if (g_learn_count >= ADAPTIVE_INIT_SAMPLE_COUNT)
        {
            g_ready = true;
        }

        return;
    }

    /*
     * 正常运行阶段：
     * 只在 NORMAL 状态下慢慢更新 baseline。
     *
     * baseline = alpha * 当前值 + (1 - alpha) * 上一次 baseline
     */
    uint32_t new_baseline = 0;

    new_baseline =
        ((uint32_t)ADAPTIVE_ALPHA_NUM * filtered_mv) +
        ((uint32_t)(ADAPTIVE_ALPHA_DEN - ADAPTIVE_ALPHA_NUM) * g_baseline_mv);

    new_baseline = new_baseline / ADAPTIVE_ALPHA_DEN;

    g_baseline_mv = (uint16_t)new_baseline;

#else
    (void)filtered_mv;
    (void)can_learn;
#endif
}

uint16_t adaptive_threshold_get_baseline_mv(void)
{
    return g_baseline_mv;
}

uint16_t adaptive_threshold_get_broken_threshold_mv(void)
{
#if ADAPTIVE_THRESHOLD_ENABLE

    if (false == g_ready)
    {
        return YARN_BROKEN_THRESHOLD_MV;
    }

    uint16_t broken_threshold = 0;

    if (g_baseline_mv > ADAPTIVE_BROKEN_MARGIN_MV)
    {
        broken_threshold = (uint16_t)(g_baseline_mv - ADAPTIVE_BROKEN_MARGIN_MV);
    }
    else
    {
        broken_threshold = YARN_BROKEN_THRESHOLD_MV;
    }

    broken_threshold = clamp_u16(broken_threshold,
                                 ADAPTIVE_BROKEN_MIN_MV,
                                 ADAPTIVE_BROKEN_MAX_MV);

    return broken_threshold;

#else
    return YARN_BROKEN_THRESHOLD_MV;
#endif
}

uint16_t adaptive_threshold_get_recover_threshold_mv(void)
{
#if ADAPTIVE_THRESHOLD_ENABLE

    if (false == g_ready)
    {
        return YARN_RECOVER_THRESHOLD_MV;
    }

    uint16_t broken_threshold = adaptive_threshold_get_broken_threshold_mv();
    uint16_t recover_threshold = (uint16_t)(broken_threshold + ADAPTIVE_HYSTERESIS_MV);

    return recover_threshold;

#else
    return YARN_RECOVER_THRESHOLD_MV;
#endif
}

bool adaptive_threshold_is_ready(void)
{
    return g_ready;
}
