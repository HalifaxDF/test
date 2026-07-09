/**
 * @file    temperature.h
 * @brief   温度处理模块 — DHT11 读取 + 范围校验 + UI 更新
 *
 * 每 1 秒（tick_1s_raised）读取一次 DHT11 温度，
 * 范围内（10~50°C）且值变化时才刷新屏幕显示。
 */

#ifndef __TEMPERATURE_H
#define __TEMPERATURE_H

#include "ch32v30x.h"

/**
 * @brief  温度处理主循环（每 1 秒执行一次）
 *
 * 流程：
 *   1. 检查 tick_1s_raised（仅读不写）
 *   2. 读 DHT11，过滤无效值（<10 或 >50）
 *   3. 与上次有效值比较，变化时才更新 UI
 */
void    Temperature_Process(void);

/**
 * @brief  获取最近一次有效温度值
 * @return 温度值（°C），范围 10~50，上电首次返回 0
 */
uint8_t Temperature_GetValue(void);

#endif
