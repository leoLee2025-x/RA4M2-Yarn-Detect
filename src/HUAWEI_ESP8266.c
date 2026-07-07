#include "HUAWEI_ESP8266.h"

static char cmd[512];

/**
 * 向 ESP8266 发送 AT 指令并等待返回 OK
 */
bool ESP8266_SendCmdWaitOk(const char * cmd_s, uint32_t timeout_ms)
{
    fsp_err_t err;
    uint32_t wait_time = 0;

    RxLine = 0;
    memset(wifi_rb, 0, WIFI_RX_BUF_SZ);
    Rx_flag_finish = 0;

    err = R_SCI_UART_Write(&g_uart4_ctrl, (uint8_t *)cmd_s, strlen(cmd_s));
    printf("MCU->ESP8266: %s", cmd_s);

    if (FSP_SUCCESS != err)
    {
        printf("UART4 send failed\r\n");
        return false;
    }

    while (wait_time < timeout_ms)
    {
        if (strstr((char *)wifi_rb, "OK") != NULL)
        {
            printf("ESP8266 OK\r\n");
            return true;
        }

        if ((strstr((char *)wifi_rb, "ERROR") != NULL) ||
            (strstr((char *)wifi_rb, "FAIL") != NULL))
        {
            printf("ESP8266 ERROR/FAIL\r\n");
            printf("RX: %s\r\n", wifi_rb);
            return false;
        }

        R_BSP_SoftwareDelay(1, BSP_DELAY_UNITS_MILLISECONDS);
        wait_time++;
    }

    printf("ESP8266 timeout\r\n");
    printf("CMD: %s\r\n", cmd_s);
    printf("RX: %s\r\n", wifi_rb);

    return false;
}

/**
 * 设置 ESP8266 为 Station 模式
 */
bool ESP8266_SetWiFiMode(void)
{
    snprintf(cmd, sizeof(cmd), "AT+CWMODE=1\r\n");

    printf("Set WiFi Mode Station...\r\n");

    bool ret = ESP8266_SendCmdWaitOk(cmd, 10000);

    memset(cmd, 0, sizeof(cmd));
    return ret;
}

/**
 * 连接 Wi-Fi
 */
bool ESP8266_ConnectWiFi(void)
{
    snprintf(cmd,
             sizeof(cmd),
             "AT+CWJAP=\"%s\",\"%s\"\r\n",
             WIFI_SSID,
             WIFI_PASSWORD);

    printf("Connect WiFi SSID=%s ...\r\n", WIFI_SSID);

    bool ret = ESP8266_SendCmdWaitOk(cmd, 20000);

    memset(cmd, 0, sizeof(cmd));
    return ret;
}

/**
 * 配置 MQTT 用户参数
 */
bool ESP8266_MQTTUserConfig(void)
{
    snprintf(cmd,
             sizeof(cmd),
             "AT+MQTTUSERCFG=0,1,\"%s\",\"%s\",\"%s\",0,0,\"\"\r\n",
             MQTT_CLIENTID,
             MQTT_USER,
             MQTT_PASS);

    printf("Configure MQTT user...\r\n");

    bool ret = ESP8266_SendCmdWaitOk(cmd, 10000);

    memset(cmd, 0, sizeof(cmd));
    return ret;
}

/**
 * 连接 MQTT 服务器
 */
bool ESP8266_MQTTConnect(void)
{
    snprintf(cmd,
             sizeof(cmd),
             "AT+MQTTCONN=0,\"%s\",%s,1\r\n",
             MQTT_BROKER,
             MQTT_PORT);

    printf("Connect MQTT %s:%s ...\r\n", MQTT_BROKER, MQTT_PORT);

    bool ret = ESP8266_SendCmdWaitOk(cmd, 15000);

    memset(cmd, 0, sizeof(cmd));
    return ret;
}

/**
 * 订阅下行主题
 */
bool ESP8266_MQTTSubscribe(void)
{
    snprintf(cmd,
             sizeof(cmd),
             "AT+MQTTSUB=0,\"%s\",1\r\n",
             MQTT_SUB_TOPIC);

    printf("Subscribe topic: %s\r\n", MQTT_SUB_TOPIC);

    bool ret = ESP8266_SendCmdWaitOk(cmd, 10000);

    memset(cmd, 0, sizeof(cmd));
    return ret;
}

/**
 * 8路断纱检测属性上报
 */
bool ESP8266_MQTTPublishYarn(uint8_t system_status,
                             uint8_t broken_mask,
                             uint8_t blocked_mask,
                             const uint16_t ch_mv[8])
{
    char payload[512];

    memset(payload, 0, sizeof(payload));
    memset(cmd, 0, sizeof(cmd));

    /*
     * 你的华为云物模型属性：
     * system_status
     * broken_mask
     * blocked_mask
     * ch0_mv ~ ch7_mv
     */
    int payload_len = snprintf(payload,
                               sizeof(payload),
                               "{\"services\":[{\"service_id\":\"voltage\",\"properties\":{"
                               "\"system_status\":%u,"
                               "\"broken_mask\":%u,"
                               "\"blocked_mask\":%u,"
                               "\"ch0_mv\":%u,"
                               "\"ch1_mv\":%u,"
                               "\"ch2_mv\":%u,"
                               "\"ch3_mv\":%u,"
                               "\"ch4_mv\":%u,"
                               "\"ch5_mv\":%u,"
                               "\"ch6_mv\":%u,"
                               "\"ch7_mv\":%u"
                               "}}]}",
                               system_status,
                               broken_mask,
                               blocked_mask,
                               ch_mv[0],
                               ch_mv[1],
                               ch_mv[2],
                               ch_mv[3],
                               ch_mv[4],
                               ch_mv[5],
                               ch_mv[6],
                               ch_mv[7]);

    if ((payload_len <= 0) || (payload_len >= (int)sizeof(payload)))
    {
        printf("Yarn payload build failed\r\n");
        return false;
    }

    /*
     * AT+MQTTPUBRAW 这里长度必须等于 payload 的真实字节数。
     * 不能再写死 70。
     */
    snprintf(cmd,
             sizeof(cmd),
             "AT+MQTTPUBRAW=0,\"%s\",%d,1,0\r\n",
             MQTT_PUB_TOPIC,
             payload_len);

    printf("MQTT publish raw len=%d\r\n", payload_len);
    printf("Payload: %s\r\n", payload);

    bool ret = ESP8266_SendCmdWaitOk(cmd, 10000);

    if (true == ret)
    {
        /*
         * 注意：这里不要额外加 \r\n。
         * 因为 AT+MQTTPUBRAW 要发送指定长度的数据。
         */
        ret = ESP8266_SendCmdWaitOk(payload, 10000);

        if (true == ret)
        {
            printf("Yarn data publish OK\r\n");
        }
        else
        {
            printf("Yarn payload send failed\r\n");
        }

        return ret;
    }
    else
    {
        printf("MQTTPUBRAW command failed\r\n");
        return false;
    }
}

/**
 * 兼容旧 Demo 的函数
 * 后面你的正式项目不用它。
 */
bool ESP8266_MQTTPublish(float temperature)
{
    uint16_t demo_mv[8];

    for (uint8_t i = 0; i < 8; i++)
    {
        demo_mv[i] = (uint16_t)(temperature * 1000.0f);
    }

    return ESP8266_MQTTPublishYarn(0, 0, 0, demo_mv);
}

/**
 * ESP8266 初始化
 */
void ESP8266_Init(void)
{
    bool ok;

    printf("Initialize ESP8266 module...\r\n");

    printf("ESP8266_SetWiFiMode\r\n");
    ok = ESP8266_SetWiFiMode();
    if (!ok)
    {
        printf("ESP8266_SetWiFiMode failed\r\n");
        return;
    }

    printf("ESP8266_ConnectWiFi\r\n");
    ok = ESP8266_ConnectWiFi();
    if (!ok)
    {
        printf("ESP8266_ConnectWiFi failed\r\n");
        return;
    }

    printf("ESP8266_MQTTUserConfig\r\n");
    ok = ESP8266_MQTTUserConfig();
    if (!ok)
    {
        printf("ESP8266_MQTTUserConfig failed\r\n");
        return;
    }

    printf("ESP8266_MQTTConnect\r\n");
    ok = ESP8266_MQTTConnect();
    if (!ok)
    {
        printf("ESP8266_MQTTConnect failed\r\n");
        return;
    }

    printf("ESP8266_MQTTSubscribe\r\n");
    ok = ESP8266_MQTTSubscribe();
    if (!ok)
    {
        printf("ESP8266_MQTTSubscribe failed, but publish can continue\r\n");
    }

    printf("ESP8266 init completed\r\n");
}

/**
 * 预留循环函数
 */
void ESP8266_Loop(void)
{
    /* 目前先不用 */
}
