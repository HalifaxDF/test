/**
 * @file    wifi_ctrl.h
 * @brief   WiFi 应用层 — OneNET MQTT 上报与指令处理
 *
 * 两态状态机：
 *   WIFI_INIT      — 正在初始化 WiFi + MQTT 连接
 *   WIFI_CONNECTED — MQTT 已连接，周期性上报数据 + 接收云指令
 *
 * 通过 ESP01S（USART3 AT 指令）与 OneNET 云平台通信。
 */

#ifndef __WIFI_CTRL_H
#define __WIFI_CTRL_H

#include "ch32v30x.h"

/**
 * @brief  WiFi 应用层主循环处理
 *
 * WIFI_INIT 状态：调用 ESP01S_Init() 完成 WiFi + MQTT 连接流程
 * WIFI_CONNECTED 状态：
 *   - 接收云平台下发的指令（ParseCommand 解析）
 *   - 每 WIFI_REPORT_INTERVAL 秒上报一次设备属性
 */
void WiFi_Process(void);

#endif
