#include "yarn_detect.h"
#include "app_config.h"

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

typedef struct
{
    /* 3点中值滤波缓存 */
    uint16_t median_buffer[FILTER_MEDIAN_WINDOW_SIZE];
    uint8_t buffer_index;
    uint8_t buffer_count;

    /* EMA滤波 */
    uint16_t filtered_mv;
    bool filter_initialized;

    /* AI自适应基准 */
    uint16_t baseline_mv;
    uint8_t learn_count;
    bool ai_ready;

    /* 双阈值状态保持 */
    bool yarn_broken;

    /* 对外显示信息 */
    uint16_t input_mv;
    uint16_t broken_threshold_mv;
    uint16_t recover_threshold_mv;
    yarn_state_t state;
} yarn_channel_context_t;

/* 8路独立上下文 */
static yarn_channel_context_t g_yarn_ch[MUX_CHANNEL_NUM];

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

/* 获取某一路的中值 */
static uint16_t yarn_filter_get_median(uint8_t channel)
{
    yarn_channel_context_t * p_ch = &g_yarn_ch[channel];

    uint16_t temp[FILTER_MEDIAN_WINDOW_SIZE];

    for (uint8_t i = 0; i < p_ch->buffer_count; i++)
    {
        temp[i] = p_ch->median_buffer[i];
    }

    for (uint8_t i = 0; i < p_ch->buffer_count; i++)
    {
        for (uint8_t j = 0; j + 1 < p_ch->buffer_count - i; j++)
        {
            if (temp[j] > temp[j + 1])
            {
                uint16_t t = temp[j];
                temp[j] = temp[j + 1];
                temp[j + 1] = t;
            }
        }
    }

    return temp[p_ch->buffer_count / 2U];
}

/* 每一路独立滤波 */
static uint16_t yarn_filter_update(uint8_t channel, uint16_t input_mv)
{
    yarn_channel_context_t * p_ch = &g_yarn_ch[channel];

    p_ch->median_buffer[p_ch->buffer_index] = input_mv;

    p_ch->buffer_index++;
    if (p_ch->buffer_index >= FILTER_MEDIAN_WINDOW_SIZE)
    {
        p_ch->buffer_index = 0;
    }

    if (p_ch->buffer_count < FILTER_MEDIAN_WINDOW_SIZE)
    {
        p_ch->buffer_count++;
    }

    uint16_t median_mv = yarn_filter_get_median(channel);

    if (false == p_ch->filter_initialized)
    {
        p_ch->filtered_mv = median_mv;
        p_ch->filter_initialized = true;
    }
    else
    {
        uint32_t new_value = 0;

        new_value =
            ((uint32_t)FILTER_EMA_ALPHA_NUM * median_mv) +
            ((uint32_t)(FILTER_EMA_ALPHA_DEN - FILTER_EMA_ALPHA_NUM) * p_ch->filtered_mv);

        new_value = new_value / FILTER_EMA_ALPHA_DEN;

        p_ch->filtered_mv = (uint16_t)new_value;
    }

    return p_ch->filtered_mv;
}

static uint16_t yarn_get_broken_threshold(uint8_t channel)
{
    yarn_channel_context_t * p_ch = &g_yarn_ch[channel];

#if ADAPTIVE_THRESHOLD_ENABLE

    if (false == p_ch->ai_ready)
    {
        return YARN_BROKEN_THRESHOLD_MV;
    }

    uint16_t threshold_mv = YARN_BROKEN_THRESHOLD_MV;

    if (p_ch->baseline_mv > ADAPTIVE_BROKEN_MARGIN_MV)
    {
        threshold_mv = (uint16_t)(p_ch->baseline_mv - ADAPTIVE_BROKEN_MARGIN_MV);
    }

    threshold_mv = clamp_u16(threshold_mv,
                             ADAPTIVE_BROKEN_MIN_MV,
                             ADAPTIVE_BROKEN_MAX_MV);

    return threshold_mv;

#else
    return YARN_BROKEN_THRESHOLD_MV;
#endif
}

static uint16_t yarn_get_recover_threshold(uint8_t channel)
{
#if ADAPTIVE_THRESHOLD_ENABLE

    yarn_channel_context_t * p_ch = &g_yarn_ch[channel];

    if (false == p_ch->ai_ready)
    {
        return YARN_RECOVER_THRESHOLD_MV;
    }

    uint16_t broken_threshold = yarn_get_broken_threshold(channel);

    return (uint16_t)(broken_threshold + ADAPTIVE_HYSTERESIS_MV);

#else
    return YARN_RECOVER_THRESHOLD_MV;
#endif
}

/* 每一路独立AI学习 */
static void yarn_adaptive_learn(uint8_t channel, uint16_t filtered_mv, bool can_learn)
{
#if ADAPTIVE_THRESHOLD_ENABLE

    yarn_channel_context_t * p_ch = &g_yarn_ch[channel];

    if (false == can_learn)
    {
        return;
    }

    if ((filtered_mv < ADAPTIVE_LEARN_MIN_MV) ||
        (filtered_mv > ADAPTIVE_LEARN_MAX_MV))
    {
        return;
    }

    /* 初始学习阶段 */
    if (false == p_ch->ai_ready)
    {
        if (0U == p_ch->learn_count)
        {
            p_ch->baseline_mv = filtered_mv;
        }
        else
        {
            uint32_t sum = 0;

            sum = ((uint32_t)p_ch->baseline_mv * p_ch->learn_count) + filtered_mv;
            p_ch->baseline_mv = (uint16_t)(sum / (p_ch->learn_count + 1U));
        }

        p_ch->learn_count++;

        if (p_ch->learn_count >= ADAPTIVE_INIT_SAMPLE_COUNT)
        {
            p_ch->ai_ready = true;
        }

        return;
    }

    /* 正常运行阶段慢速更新 baseline */
    uint32_t new_baseline = 0;

    new_baseline =
        ((uint32_t)ADAPTIVE_ALPHA_NUM * filtered_mv) +
        ((uint32_t)(ADAPTIVE_ALPHA_DEN - ADAPTIVE_ALPHA_NUM) * p_ch->baseline_mv);

    new_baseline = new_baseline / ADAPTIVE_ALPHA_DEN;

    p_ch->baseline_mv = (uint16_t)new_baseline;

#else
    (void)channel;
    (void)filtered_mv;
    (void)can_learn;
#endif
}

void yarn_detect_init(void)
{
    for (uint8_t ch = 0; ch < MUX_CHANNEL_NUM; ch++)
    {
        yarn_channel_context_t * p_ch = &g_yarn_ch[ch];

        for (uint8_t i = 0; i < FILTER_MEDIAN_WINDOW_SIZE; i++)
        {
            p_ch->median_buffer[i] = 0;
        }

        p_ch->buffer_index = 0;
        p_ch->buffer_count = 0;

        p_ch->filtered_mv = 0;
        p_ch->filter_initialized = false;

        p_ch->baseline_mv = 0;
        p_ch->learn_count = 0;
        p_ch->ai_ready = false;

        p_ch->yarn_broken = false;

        p_ch->input_mv = 0;
        p_ch->broken_threshold_mv = YARN_BROKEN_THRESHOLD_MV;
        p_ch->recover_threshold_mv = YARN_RECOVER_THRESHOLD_MV;
        p_ch->state = YARN_STATE_NORMAL;
    }
}

yarn_state_t yarn_detect_update(uint8_t channel, uint16_t input_mv)
{
    if (channel >= MUX_CHANNEL_NUM)
    {
        return YARN_STATE_NORMAL;
    }

    yarn_channel_context_t * p_ch = &g_yarn_ch[channel];

    p_ch->input_mv = input_mv;

    uint16_t filtered_mv = yarn_filter_update(channel, input_mv);

    p_ch->broken_threshold_mv = yarn_get_broken_threshold(channel);
    p_ch->recover_threshold_mv = yarn_get_recover_threshold(channel);

    /*
     * BLOCKED 用瞬时电压判断，响应最快。
     * BROKEN / NORMAL 用滤波电压判断，避免误报警。
     */
    if (input_mv >= SENSOR_BLOCKED_THRESHOLD_MV)
    {
        p_ch->state = YARN_STATE_BLOCKED;

        yarn_adaptive_learn(channel, filtered_mv, false);

        return p_ch->state;
    }

    /*
     * 双阈值断纱判断
     */
    if (false == p_ch->yarn_broken)
    {
        if (filtered_mv < p_ch->broken_threshold_mv)
        {
            p_ch->yarn_broken = true;
        }
    }
    else
    {
        if (filtered_mv > p_ch->recover_threshold_mv)
        {
            p_ch->yarn_broken = false;
        }
    }

    if (p_ch->yarn_broken)
    {
        p_ch->state = YARN_STATE_BROKEN;
    }
    else
    {
        p_ch->state = YARN_STATE_NORMAL;
    }

    /*
     * 只有稳定 NORMAL 才允许学习。
     */
    bool can_learn = false;

    uint32_t learn_threshold =
        (uint32_t)p_ch->recover_threshold_mv + ADAPTIVE_LEARN_GUARD_MV;

    if ((YARN_STATE_NORMAL == p_ch->state) &&
        ((uint32_t)filtered_mv > learn_threshold) &&
        (input_mv < SENSOR_BLOCKED_THRESHOLD_MV))
    {
        can_learn = true;
    }

    yarn_adaptive_learn(channel, filtered_mv, can_learn);

    /* 学习后刷新阈值 */
    p_ch->broken_threshold_mv = yarn_get_broken_threshold(channel);
    p_ch->recover_threshold_mv = yarn_get_recover_threshold(channel);

    return p_ch->state;
}

void yarn_detect_get_info(uint8_t channel, yarn_channel_info_t * p_info)
{
    if ((channel >= MUX_CHANNEL_NUM) || (NULL == p_info))
    {
        return;
    }

    yarn_channel_context_t * p_ch = &g_yarn_ch[channel];

    p_info->input_mv = p_ch->input_mv;
    p_info->filtered_mv = p_ch->filtered_mv;
    p_info->baseline_mv = p_ch->baseline_mv;
    p_info->broken_threshold_mv = p_ch->broken_threshold_mv;
    p_info->recover_threshold_mv = p_ch->recover_threshold_mv;
    p_info->ai_ready = p_ch->ai_ready;
    p_info->state = p_ch->state;
}

const char * yarn_detect_state_string(yarn_state_t state)
{
    switch (state)
    {
        case YARN_STATE_NORMAL:
            return "NORMAL";

        case YARN_STATE_BROKEN:
            return "BROKEN";

        case YARN_STATE_BLOCKED:
            return "BLOCKED";

        default:
            return "UNKNOWN";
    }
}
