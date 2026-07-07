#include "sensor_adc.h"
#include "app_config.h"

#include <stdbool.h>
#include <stddef.h>

/* ADC 扫描完成标志位 */
static volatile bool g_adc_scan_complete = false;

/*
 * ADC 回调函数
 * 注意：FSP 里面 ADC 的 Callback 要填 adc_callback
 */
void adc_callback(adc_callback_args_t *p_args)
{
    FSP_PARAMETER_NOT_USED(p_args);

    g_adc_scan_complete = true;
}

/*
 * 初始化 ADC
 */
fsp_err_t sensor_adc_init(void)
{
    fsp_err_t err = FSP_SUCCESS;

    /* 打开 ADC0 */
    err = R_ADC_Open(&g_adc0_ctrl, &g_adc0_cfg);
    if (FSP_SUCCESS != err)
    {
        return err;
    }

    /* 配置 ADC 扫描通道，也就是 AN012/P014 */
    err = R_ADC_ScanCfg(&g_adc0_ctrl, &g_adc0_channel_cfg);
    if (FSP_SUCCESS != err)
    {
        return err;
    }

    return FSP_SUCCESS;
}

/*
 * 读取 ADC 原始值
 */
fsp_err_t sensor_adc_read_raw(uint16_t *p_raw)
{
    if (NULL == p_raw)
    {
        return FSP_ERR_ASSERTION;
    }

    fsp_err_t err = FSP_SUCCESS;

    g_adc_scan_complete = false;

    /* 启动一次 ADC 扫描 */
    err = R_ADC_ScanStart(&g_adc0_ctrl);
    if (FSP_SUCCESS != err)
    {
        return err;
    }

    /*
     * 等待 ADC 扫描完成
     * 加 timeout 是为了防止配置错了以后程序一直卡死
     */
    uint32_t timeout = 1000000U;

    while ((!g_adc_scan_complete) && (timeout > 0U))
    {
        timeout--;
    }

    if (0U == timeout)
    {
        return FSP_ERR_TIMEOUT;
    }

    /* 读取 AN012/P014 的 ADC 值 */
    err = R_ADC_Read(&g_adc0_ctrl, SENSOR_ADC_CHANNEL, p_raw);
    if (FSP_SUCCESS != err)
    {
        return err;
    }

    return FSP_SUCCESS;
}

/*
 * ADC 原始值换算成 mV
 * raw = 0      -> 0mV
 * raw = 4095   -> 3300mV
 */
uint16_t sensor_adc_raw_to_mv(uint16_t raw)
{
    uint32_t mv = ((uint32_t)raw * ADC_REF_MV) / ADC_MAX_VALUE;

    return (uint16_t)mv;
}

/*
 * 读取 ADC，并换算成 mV
 */
fsp_err_t sensor_adc_read_mv(uint16_t *p_mv, uint16_t *p_raw)
{
    if ((NULL == p_mv) || (NULL == p_raw))
    {
        return FSP_ERR_ASSERTION;
    }

    fsp_err_t err = sensor_adc_read_raw(p_raw);
    if (FSP_SUCCESS != err)
    {
        return err;
    }

    *p_mv = sensor_adc_raw_to_mv(*p_raw);

    return FSP_SUCCESS;
}
