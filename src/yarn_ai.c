#include "yarn_ai.h"
#include "weights.h"

static void yarn_ai_extract_features(const float window_mv[YARN_AI_WINDOW_SIZE][YARN_AI_CHANNEL_NUM],
                                     float features[YARN_AI_FEATURE_NUM])
{
    /*
     * features[0~7]   = 8 路平均值
     * features[8~15]  = 8 路最小值
     */

    for (uint32_t ch = 0; ch < YARN_AI_CHANNEL_NUM; ch++)
    {
        float sum = 0.0f;
        float min_value = window_mv[0][ch];

        for (uint32_t i = 0; i < YARN_AI_WINDOW_SIZE; i++)
        {
            float v = window_mv[i][ch];

            sum += v;

            if (v < min_value)
            {
                min_value = v;
            }
        }

        features[ch] = sum / (float)YARN_AI_WINDOW_SIZE;
        features[8 + ch] = min_value;
    }
}

yarn_ai_result_t yarn_ai_predict(const float window_mv[YARN_AI_WINDOW_SIZE][YARN_AI_CHANNEL_NUM])
{
    float features[YARN_AI_FEATURE_NUM];
    float logits[YARN_AI_CLASS_NUM];

    yarn_ai_extract_features(window_mv, features);

    /*
     * Logistic Regression 推理：
     *
     * 1. 先标准化：
     *    z = (feature - mean) / scale
     *
     * 2. 再算每一类分数：
     *    logit = W * z + B
     *
     * 3. 分数最大的类别就是预测结果
     */

    for (uint32_t cls = 0; cls < YARN_AI_CLASS_NUM; cls++)
    {
        float score = YARN_AI_B[cls];

        for (uint32_t i = 0; i < YARN_AI_FEATURE_NUM; i++)
        {
            float scale = YARN_AI_SCALER_SCALE[i];

            if (scale == 0.0f)
            {
                scale = 1.0f;
            }

            float z = (features[i] - YARN_AI_SCALER_MEAN[i]) / scale;

            score += YARN_AI_W[cls][i] * z;
        }

        logits[cls] = score;
    }

    uint32_t best_class = 0;
    float best_score = logits[0];

    for (uint32_t cls = 1; cls < YARN_AI_CLASS_NUM; cls++)
    {
        if (logits[cls] > best_score)
        {
            best_score = logits[cls];
            best_class = cls;
        }
    }

    return (yarn_ai_result_t)best_class;
}

const char * yarn_ai_get_label_name(yarn_ai_result_t result)
{
    switch (result)
    {
        case YARN_AI_RESULT_NORMAL:
            return "normal";

        case YARN_AI_RESULT_BROKEN:
            return "broken";

        case YARN_AI_RESULT_BLOCKED:
            return "blocked";

        default:
            return "unknown";
    }
}
