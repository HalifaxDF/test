/**
 * @file    gas_sensor.h
 * @brief   MQ-5 可燃气体传感器驱动 — 状态定义与 API
 *
 * MQ-5 检测液化气、天然气、煤气等可燃气体。
 * 使用数字输出（DO），低电平 = 报警。
 *
 * 三状态定义：
 *   GAS_STATE_INIT    = 0 — 预热中（上电后约 5 秒）
 *   GAS_STATE_NORMAL  = 1 — 正常（无气体泄漏）
 *   GAS_STATE_ALARM   = 2 — 报警（检测到可燃气体）
 */

#ifndef __GAS_SENSOR_H
#define __GAS_SENSOR_H

#include "ch32v30x.h"

/* ── 气体传感器状态 ── */
#define GAS_STATE_INIT     0   /* 预热中 — 灰色 */
#define GAS_STATE_NORMAL   1   /* 正常   — 绿色 */
#define GAS_STATE_ALARM    2   /* 异常   — 冰蓝色（报警色） */

/**
 * @brief  MQ-5 DO 引脚初始化（PB1 上拉输入）
 */
void    Gas_DO_Init(void);

/**
 * @brief  气体传感器主循环处理
 *
 * 预热阶段：累计 tick_1s_raised 达 GAS_WARMUP_SEC 后进入正常检测
 * 正常检测：读取 PB1 DO 电平，低电平 = 报警（1 次即触发）
 */
void    Gas_Process(void);

/**
 * @brief  获取当前气体状态
 * @return GAS_STATE_INIT / NORMAL / ALARM
 */
uint8_t Gas_GetState(void);

#endif
