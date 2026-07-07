#include "hal_data.h"
#include "app_config.h"
#include "mux_select.h"
#include "sensor_adc.h"
#include "yarn_detect.h"
#include "alarm_module.h"
#include "motor_control.h"
#include "status_led.h"
#include "oled_display.h"
#include "HUAWEI_ESP8266.h"
#include "yarn_ai.h"

#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

fsp_err_t err = FSP_SUCCESS;

/* =========================
 * UART9：调试串口 printf
 * ========================= */
volatile bool uart_send_complete_flag = false;

/* =========================
 * UART4：ESP8266 WiFi 串口
 * HUAWEI_ESP8266.c 里面会用这些变量
 * ========================= */
uint8_t  wifi_rb[WIFI_RX_BUF_SZ] = {0};
uint16_t RxLine = 0;
uint8_t  Rx_flag_finish = 0;
uint8_t  gpt0_flag = 0;
bool     uart4_tx_flag = false;

/* =========================
 * OLED 官方驱动 oled.c 需要这两个全局变量
 * 现在 OLED 临时关闭，但变量先保留，避免编译依赖问题
 * ========================= */
i2c_master_event_t i2c_event = I2C_MASTER_EVENT_ABORTED;
int timeout_ms = 100000;

/* =========================
 * 功能开关
 * ========================= */

/*
 * OLED 临时关闭
 *
 * 0：完全不初始化 OLED，也不刷新 OLED
 * 1：开启 OLED
 */
#define OLED_ENABLE            0

/*
 * WiFi 云端上报开关
 *
 * 0：关闭 WiFi
 * 1：开启 ESP8266_Init() 和华为云上报
 */
#define WIFI_CLOUD_ENABLE      1

/*
 * TinyML 推理开关
 *
 * 0：不执行 AI 推理
 * 1：启用 yarn_ai_predict()
 *
 * 当前版本：AI 只打印结果，不接管报警器/继电器控制。
 */
#define TINYML_INFER_ENABLE    1


/* UART9 回调：printf 用 */
void user_uart_callback(uart_callback_args_t * p_args)
{
    if (p_args->event == UART_EVENT_TX_COMPLETE)
    {
        uart_send_complete_flag = true;
    }
}

/* UART4 回调：ESP8266 接收 AT 返回 */
void user_uart4_callback(uart_callback_args_t * p_args)
{
    if (NULL == p_args)
    {
        return;
    }

    if (p_args->event == UART_EVENT_RX_CHAR)
    {
        if (RxLine < (WIFI_RX_BUF_SZ - 1U))
        {
            wifi_rb[RxLine++] = (uint8_t)p_args->data;
            wifi_rb[RxLine] = '\0';
        }

        Rx_flag_finish = 1;
    }
    else if (p_args->event == UART_EVENT_TX_COMPLETE)
    {
        uart4_tx_flag = true;
    }
}

/* I2C 回调：OLED 使用。OLED 临时关闭，但函数先保留 */
void i2c_master_callback(i2c_master_callback_args_t * p_args)
{
    i2c_event = I2C_MASTER_EVENT_ABORTED;

    if (NULL != p_args)
    {
        i2c_event = p_args->event;
    }
}


#ifdef __GNUC__
#define PUTCHAR_PROTOTYPE int __io_putchar(int ch)
#else
#define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)
#endif

PUTCHAR_PROTOTYPE
{
    uart_send_complete_flag = false;

    err = R_SCI_UART_Write(&g_uart9_ctrl, (uint8_t *)&ch, 1);
    if (FSP_SUCCESS != err)
    {
        __BKPT();
    }

    while (uart_send_complete_flag == false)
    {
    }

    return ch;
}

int _write(int fd, char * pBuffer, int size)
{
    FSP_PARAMETER_NOT_USED(fd);

    for (int i = 0; i < size; i++)
    {
        __io_putchar(*pBuffer++);
    }

    return size;
}


FSP_CPP_HEADER
void R_BSP_WarmStart(bsp_warm_start_event_t event);
FSP_CPP_FOOTER


static uint8_t get_system_status(uint8_t broken_mask, uint8_t blocked_mask)
{
    if ((broken_mask != 0U) && (blocked_mask != 0U))
    {
        return 3U;     /* 断纱 + 遮挡 */
    }
    else if (broken_mask != 0U)
    {
        return 1U;     /* 断纱 */
    }
    else if (blocked_mask != 0U)
    {
        return 2U;     /* 遮挡 */
    }
    else
    {
        return 0U;     /* 正常 */
    }
}


#if TINYML_INFER_ENABLE

/*
 * TinyML 实时推理窗口：
 *
 * Python 训练时使用：
 *   WINDOW_SIZE = 10
 *   8 路电压：ch0_mv ~ ch7_mv
 *
 * MCU 端攒够 10 次完整 8 路采样后，再调用 yarn_ai_predict()。
 */
static float ai_window[YARN_AI_WINDOW_SIZE][YARN_AI_CHANNEL_NUM] = {0};
static uint8_t ai_window_pos = 0;
static uint8_t ai_window_count = 0;

static bool ai_push_sample_and_predict(uint16_t ch_mv[MUX_CHANNEL_NUM],
                                       yarn_ai_result_t * p_result)
{
    for (uint8_t ch = 0; ch < YARN_AI_CHANNEL_NUM; ch++)
    {
        ai_window[ai_window_pos][ch] = (float)ch_mv[ch];
    }

    ai_window_pos++;

    if (ai_window_pos >= YARN_AI_WINDOW_SIZE)
    {
        ai_window_pos = 0;
    }

    if (ai_window_count < YARN_AI_WINDOW_SIZE)
    {
        ai_window_count++;
    }

    if (ai_window_count < YARN_AI_WINDOW_SIZE)
    {
        return false;
    }

    float ordered_window[YARN_AI_WINDOW_SIZE][YARN_AI_CHANNEL_NUM];

    for (uint8_t i = 0; i < YARN_AI_WINDOW_SIZE; i++)
    {
        uint8_t src_index = (uint8_t)((ai_window_pos + i) % YARN_AI_WINDOW_SIZE);

        for (uint8_t ch = 0; ch < YARN_AI_CHANNEL_NUM; ch++)
        {
            ordered_window[i][ch] = ai_window[src_index][ch];
        }
    }

    *p_result = yarn_ai_predict(ordered_window);

    return true;
}

#endif


void hal_entry(void)
{
    alarm_init();
    motor_init();
    yellow_led_init();

    /*
     * 启动时先明确关闭外设，避免报警器/继电器因默认电平误触发。
     */
    alarm_off();
    motor_stop();
    yellow_led_off();

    /* 打开 UART9：调试串口 */
    err = R_SCI_UART_Open(&g_uart9_ctrl, &g_uart9_cfg);
    if (FSP_SUCCESS != err)
    {
        __BKPT();
    }

    printf("System boot...\r\n");

    /* 打开 UART4：ESP8266 WiFi */
    err = R_SCI_UART_Open(&g_uart4_ctrl, &g_uart4_cfg);
    if (FSP_SUCCESS != err)
    {
        printf("UART4 open failed\r\n");
        __BKPT();
    }

    /* 打开 ADC */
    err = sensor_adc_init();
    if (FSP_SUCCESS != err)
    {
        printf("ADC init failed\r\n");
        __BKPT();
    }

#if OLED_ENABLE
    /*
     * OLED 临时关闭时，不打开 I2C。
     * 这样可以避开 OLED_Init / OLED_WR_Byte 里的 assert 卡死。
     */
    err = R_IIC_MASTER_Open(&g_i2c_master0_ctrl, &g_i2c_master0_cfg);
    if (FSP_SUCCESS != err)
    {
        printf("I2C open failed\r\n");
        __BKPT();
    }
#endif

    mux_select_init();
    yarn_detect_init();

#if OLED_ENABLE
    oled_display_init();
#else
    printf("OLED disabled\r\n");
#endif

    printf("8CH Yarn Detect Start\r\n");
    printf("TinyML infer: %s\r\n", TINYML_INFER_ENABLE ? "ON" : "OFF");
    printf("WiFi cloud: %s\r\n", WIFI_CLOUD_ENABLE ? "ON" : "OFF");

#if WIFI_CLOUD_ENABLE
    /*
     * 如果 WiFi 影响现场稳定，可以把 WIFI_CLOUD_ENABLE 改成 0。
     */
    ESP8266_Init();
#endif

    while (1)
    {
        bool any_broken = false;
        bool any_blocked = false;

        uint8_t broken_mask = 0;
        uint8_t blocked_mask = 0;
        uint8_t system_status = 0;

        uint16_t ch_mv[MUX_CHANNEL_NUM] = {0};

        for (uint8_t ch = 0; ch < MUX_CHANNEL_NUM; ch++)
        {
            uint16_t adc_raw = 0;
            uint16_t voltage_mv = 0;

            mux_select_channel(ch);

            err = sensor_adc_read_mv(&voltage_mv, &adc_raw);

            if (FSP_SUCCESS == err)
            {
                yarn_state_t state = yarn_detect_update(ch, voltage_mv);

                yarn_channel_info_t info;
                yarn_detect_get_info(ch, &info);

                ch_mv[ch] = voltage_mv;

                if (YARN_STATE_BROKEN == state)
                {
                    any_broken = true;
                    broken_mask |= (uint8_t)(1U << ch);
                }

                if (YARN_STATE_BLOCKED == state)
                {
                    any_blocked = true;
                    blocked_mask |= (uint8_t)(1U << ch);
                }

                printf("CH%u raw=%u, voltage=%u.%03u V, filtered=%u.%03u V, base=%u.%03u V, th=%u.%03u/%u.%03u V, AI=%s, State=%s\r\n",
                       ch,
                       adc_raw,
                       voltage_mv / 1000,
                       voltage_mv % 1000,
                       info.filtered_mv / 1000,
                       info.filtered_mv % 1000,
                       info.baseline_mv / 1000,
                       info.baseline_mv % 1000,
                       info.broken_threshold_mv / 1000,
                       info.broken_threshold_mv % 1000,
                       info.recover_threshold_mv / 1000,
                       info.recover_threshold_mv % 1000,
                       info.ai_ready ? "READY" : "LEARNING",
                       yarn_detect_state_string(state));
            }
            else
            {
                printf("CH%u ADC read error: %d\r\n", ch, err);
            }

            R_BSP_SoftwareDelay(10, BSP_DELAY_UNITS_MILLISECONDS);
        }

#if TINYML_INFER_ENABLE
        /*
         * TinyML 只做辅助识别和串口打印。
         * 当前不参与报警器/继电器控制。
         */
        static yarn_ai_result_t ai_result = YARN_AI_RESULT_NORMAL;
        static bool ai_ready = false;
        static uint8_t ai_print_count = 0;

        ai_ready = ai_push_sample_and_predict(ch_mv, &ai_result);

        if (ai_ready)
        {
            ai_print_count++;

            if (ai_print_count >= 5U)
            {
                ai_print_count = 0;

                printf("TinyML AI result = %s\r\n",
                       yarn_ai_get_label_name(ai_result));
            }
        }
        else
        {
            printf("TinyML AI result = LEARNING\r\n");
        }
#endif

        system_status = get_system_status(broken_mask, blocked_mask);

        /*
         * 系统级输出：
         * 任意一路 BLOCKED → 板载 LED 亮
         * 任意一路 BROKEN  → 报警器响，继电器动作
         *
         * 当前报警器/继电器仍由阈值算法控制，
         * TinyML 只打印识别结果，不接管控制。
         */
        if (any_blocked)
        {
            yellow_led_on();
        }
        else
        {
            yellow_led_off();
        }

        if (any_broken)
        {
            alarm_on();
            motor_start();
        }
        else
        {
            alarm_off();
            motor_stop();
        }

#if OLED_ENABLE
        /*
         * OLED 临时关闭时，这一整段不会编译执行。
         */
        static uint8_t last_broken_mask = 0xFF;
        static uint8_t last_blocked_mask = 0xFF;
        static uint8_t oled_update_count = 0;

        oled_update_count++;

        if ((broken_mask != last_broken_mask) ||
            (blocked_mask != last_blocked_mask) ||
            (oled_update_count >= 5U))
        {
            oled_display_update(broken_mask, blocked_mask);

            last_broken_mask = broken_mask;
            last_blocked_mask = blocked_mask;
            oled_update_count = 0;
        }
#endif

#if WIFI_CLOUD_ENABLE
        /*
         * WiFi 上报不要每轮都发。
         * 这里大约每 10 轮上报一次。
         */
        static uint8_t wifi_publish_count = 0;

        wifi_publish_count++;

        if (wifi_publish_count >= 10U)
        {
            wifi_publish_count = 0;

            printf("Publish yarn data to Huawei Cloud...\r\n");

            bool pub_ok = ESP8266_MQTTPublishYarn(system_status,
                                                  broken_mask,
                                                  blocked_mask,
                                                  ch_mv);

            printf("Cloud publish: %s\r\n", pub_ok ? "OK" : "FAIL");
        }
#endif

        printf("SYSTEM: status=%u, broken=%s, blocked=%s, broken_mask=%u, blocked_mask=%u\r\n",
               system_status,
               any_broken ? "YES" : "NO",
               any_blocked ? "YES" : "NO",
               broken_mask,
               blocked_mask);

        printf("------------------------\r\n");

        R_BSP_SoftwareDelay(100, BSP_DELAY_UNITS_MILLISECONDS);
    }

#if BSP_TZ_SECURE_BUILD
    R_BSP_NonSecureEnter();
#endif
}


void R_BSP_WarmStart(bsp_warm_start_event_t event)
{
    if (BSP_WARM_START_RESET == event)
    {
#if BSP_FEATURE_FLASH_LP_VERSION != 0
        R_FACI_LP->DFLCTL = 1U;
#endif
    }

    if (BSP_WARM_START_POST_C == event)
    {
        R_IOPORT_Open(&IOPORT_CFG_CTRL, &IOPORT_CFG_NAME);

#if BSP_CFG_SDRAM_ENABLED
        R_BSP_SdramInit(true);
#endif
    }
}


#if BSP_TZ_SECURE_BUILD

FSP_CPP_HEADER
BSP_CMSE_NONSECURE_ENTRY void template_nonsecure_callable();

BSP_CMSE_NONSECURE_ENTRY void template_nonsecure_callable()
{

}
FSP_CPP_FOOTER

#endif
