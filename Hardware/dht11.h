/**
 * @file    dht11.h
 * @brief   DHT11 数字温湿度传感器驱动 — 引脚宏定义与 API 声明
 *
 * DHT11 使用单总线（1-Wire）协议，仅需一根数据线即可完成双向通信。
 * 本模块提供传感器初始化、温度读取功能。
 *
 * 硬件连接：PA8 → DHT11 DATA 引脚（需外接 4.7kΩ 上拉电阻）
 */

#ifndef __DHT11_H
#define __DHT11_H

#include "ch32v30x.h"

/* ── 引脚定义 ── */
#define DHT11_PIN    GPIO_Pin_8   /* 数据引脚：PA8 */
#define DHT11_PORT   GPIOA        /* 端口：GPIOA    */

/**
 * @brief  DHT11 GPIO 初始化（PA8 推挽输出，默认高电平）
 */
void DHT11_Init(void);

/**
 * @brief  读取 DHT11 温度值（单次完整总线协议周期）
 * @return 温度值（°C），范围 0~50。读取失败或校验错误时返回 0
 */
uint8_t DHT11_Read_Temp(void);

#endif
