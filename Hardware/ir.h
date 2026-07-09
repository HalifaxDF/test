/**
 * @file    ir.h
 * @brief   红外门传感器驱动 — 引脚定义与 API
 *
 * 使用红外对射模块检测冷仓门开关状态。
 * 硬件连接：PA6 → 红外 OUT 引脚
 *
 * 两个初始化路径：
 *   - IR_Init()：仅配 GPIO 输入（简单轮询）
 *   - IR_EXTI_Init()：配置 EXTI 中断 + 上电同步，门状态变化立即响应
 */

#ifndef __IR_H
#define __IR_H

#include "ch32v30x.h"

/* ── 引脚定义 ── */
#define IR_PIN      GPIO_Pin_6   /* 红外传感器 OUT → PA6 */
#define IR_PORT     GPIOA

/**
 * @brief  红外传感器引脚初始化（上拉输入，仅 GPIO，无中断）
 */
void IR_Init(void);

/**
 * @brief  红外 EXTI 中断初始化
 *
 * PA6 → EXTI 线 6，上升沿 + 下降沿双沿触发。
 * 上电时同步门初始状态并立即控制灯光。
 */
void IR_EXTI_Init(void);

/**
 * @brief  读取门状态（带去抖动）
 * @return 0 = 门关（红外未遮挡），1 = 门开（红外被遮挡）
 *
 * 原理：红外对射被遮挡 → OUT 高电平 → 门开
 *       红外对射正常   → OUT 低电平 → 门关
 *
 * 软件去抖动：需连续多次读到相同新值才更新稳定状态，
 * 避免红外信号瞬态毛刺引起的误判。
 */
uint8_t IR_ReadState(void);

#endif
