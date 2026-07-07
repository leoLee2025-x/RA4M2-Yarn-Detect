\# RA4M2-Yarn-Detect



基于 Renesas RA4M2 的智能纺织断纱检测系统。



本项目面向传统纺织场景中的断纱检测问题，使用 RA4M2 MINI 作为主控，结合多路光电传感器、模拟多路复用器、OLED 显示、报警模块、继电器、ESP8266 WiFi 模块和端侧 AI 识别，实现纱线状态采集、断纱判断、本地报警和云端数据上报。



\## 功能特点



\- 8 路光电传感器通道采集

\- 模拟多路复用器通道扫描

\- ADC 电压采样与软件滤波

\- 双阈值断纱判断

\- 连续多次确认，降低误报警

\- OLED 实时显示电压和状态

\- 报警器与继电器联动

\- ESP8266 WiFi 连接与 MQTT 云端上报

\- TinyML / Edge AI 工况识别预留与部署尝试



\## 硬件平台



\- 主控：Renesas RA4M2 MINI

\- 调试器：J-Link

\- 传感器：光电传感器 / 光敏检测模块

\- 多路复用器：8 路模拟通道扫描

\- 显示模块：OLED

\- 通信模块：ESP8266 WiFi

\- 执行模块：报警器、继电器



\## 主要引脚说明



| 功能 | 引脚 |

|---|---|

| MUX S0 | P001 |

| MUX S1 | P002 |

| MUX S2 | P402 |

| ADC 输入 | P014 / AN012 |

| 报警模块 | P103 |

| 继电器 | P104 |

| OLED SCL | P407 |

| OLED SDA | P408 |



\## 软件结构



```text

src/

├─ hal\_entry.c

├─ sensor\_adc.c / sensor\_adc.h

├─ mux\_select.c / mux\_select.h

├─ filter.c / filter.h

├─ yarn\_detect.c / yarn\_detect.h

├─ alarm\_module.c / alarm\_module.h

├─ motor\_control.c / motor\_control.h

├─ oled\_display.c / oled\_display.h

├─ HUAWEI\_ESP8266.c / HUAWEI\_ESP8266.h

└─ yarn\_ai.c / yarn\_ai.h
开发环境
Renesas e² studio
Renesas FSP
C language
J-Link debugger
Git / GitHub
隐私与配置说明

本仓库已移除 WiFi 密码、MQTT 密码、华为云设备密钥等敏感信息。
使用前需要在相关配置文件中填写自己的 WiFi 与云平台参数。
#define WIFI_SSID        "YOUR_WIFI_SSID"
#define WIFI_PASSWORD    "YOUR_WIFI_PASSWORD"

#define MQTT_BROKER      "YOUR_MQTT_BROKER"
#define MQTT_USER        "YOUR_MQTT_USER"
#define MQTT_PASS        "YOUR_MQTT_PASSWORD"
#define MQTT_CLIENTID    "YOUR_CLIENT_ID"

