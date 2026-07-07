#ifndef HUAWEI_ESP8266_H
#define HUAWEI_ESP8266_H

#include "hal_data.h"

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* =========================
 * Wi-Fi 和 MQTT 参数配置
 * ========================= */

/* 这里填你自己的 Wi-Fi */
#define WIFI_SSID       "你的热点名"
#define WIFI_PASSWORD   "你的密码"

/* 这里填你自己的华为云 IoTDA 参数 */
#define MQTT_BROKER     "YOUR_MQTT_BROKER"
#define MQTT_PORT       "1883"

#define MQTT_USER       "YOUR_MQTT_USER"
#define MQTT_PASS       "YOUR_MQTT_PASSWORD"
#define MQTT_CLIENTID   "YOUR_CLIENT_ID"

/* 华为云设备主题 */
#define MQTT_SUB_TOPIC  "YOUR_PUB_TOPIC"
#define MQTT_PUB_TOPIC  "YOUR_PUB_TOPIC"

/* =========================
 * UART4 接收缓冲区
 * 这些变量由 hal_entry.c 定义
 * ========================= */

#define WIFI_RX_BUF_SZ  1024

extern uint8_t  wifi_rb[WIFI_RX_BUF_SZ];
extern uint16_t RxLine;
extern uint8_t  Rx_flag_finish;
extern uint8_t  gpt0_flag;
extern bool     uart4_tx_flag;

/* =========================
 * 函数声明
 * ========================= */

void ESP8266_Init(void);
void ESP8266_Loop(void);

bool ESP8266_SetWiFiMode(void);
bool ESP8266_ConnectWiFi(void);
bool ESP8266_MQTTUserConfig(void);
bool ESP8266_MQTTConnect(void);
bool ESP8266_MQTTSubscribe(void);

bool ESP8266_SendCmdWaitOk(const char * cmd_s, uint32_t timeout_ms);

/*
 * 8路断纱项目专用属性上报
 *
 * system_status:
 * 0 = 正常
 * 1 = 有断纱
 * 2 = 有遮挡
 * 3 = 断纱 + 遮挡
 *
 * broken_mask:
 * bit0~bit7 对应 CH0~CH7 断纱状态
 *
 * blocked_mask:
 * bit0~bit7 对应 CH0~CH7 遮挡状态
 *
 * ch_mv[8]:
 * CH0~CH7 电压，单位 mV
 */
bool ESP8266_MQTTPublishYarn(uint8_t system_status,
                             uint8_t broken_mask,
                             uint8_t blocked_mask,
                             const uint16_t ch_mv[8]);

/* 兼容旧 Demo，后面不用这个 */
bool ESP8266_MQTTPublish(float temperature);

#ifdef __cplusplus
}
#endif

#endif
