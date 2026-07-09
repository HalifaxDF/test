/**
 * @file    esp01s.h
 * @brief   ESP-01S WiFi 模块驱动 — USART3 AT 指令通信接口
 *
 * ESP-01S 通过 USART3 与 MCU 通信（AT 指令集），实现：
 *   - WiFi 连接（Station 模式）
 *   - MQTT 连接 OneNET 云平台
 *   - 设备属性上报与指令订阅
 *
 * 硬件连接：
 *   底板 TXD (ESP 收) ← PB10 (MCU TX = USART3_TX)
 *   底板 RXD (ESP 发) → PB11 (MCU RX = USART3_RX)
 *
 * 通信参数：115200-N-8-1
 */

#ifndef __ESP01S_H
#define __ESP01S_H

#include "ch32v30x.h"

#define ESP_USART       USART3   /* ESP-01S 使用 USART3 */

/* ── API ── */

/**
 * @brief  ESP01S GPIO 初始化（PB10/PB11 + USART3 + NVIC 接收中断）
 *
 * 注意：PB10 在上电初期先输出高电平 200ms，防止 ESP 上电噪声干扰启动时序。
 */
void    ESP01S_GPIO_Init(void);

/**
 * @brief  ESP01S 初始连接流程（上电调用一次）
 *
 * 执行完整连接流程：
 *   1. AT+RST  — 复位
 *   2. AT       — 验证
 *   3. AT+CWMODE=1 — Station 模式
 *   4. AT+CWJAP — 连接 WiFi
 *   5. AT+MQTTUSERCFG — MQTT 用户配置
 *   6. AT+MQTTCONN — 连接 MQTT Broker
 *   7. AT+MQTTSUB — 订阅指令主题
 */
void    ESP01S_Init(void);

/**
 * @brief  查询 MQTT 连接状态
 * @return 1 = 已连接，0 = 未连接
 */
uint8_t ESP01S_IsConnected(void);

/**
 * @brief  通过 MQTT 发布数据到 OneNET 云
 * @param  data  要发布的 JSON 数据
 * @param  len   数据长度
 *
 * 自动转义 JSON 中的特殊字符（引号、反斜杠、逗号）。
 */
void    ESP01S_Send(const char *data, uint16_t len);

/**
 * @brief  读取云平台下发的指令数据
 * @param  buf      接收缓冲区
 * @param  max_len  缓冲区最大容量
 * @return >0 = 数据长度，0 = 无数据，-1 = MQTT 已断开
 *
 * 自动检测 +MQTTDISCONNECTED 状态并设置断连标志。
 * 解析 +MQTTSUBRECV 格式的 MQTT 订阅消息。
 */
int     ESP01S_Read(uint8_t *buf, uint16_t max_len);

#endif
