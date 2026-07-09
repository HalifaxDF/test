/**
 * @file    alarm.h
 * @brief   报警模块 — 门报警与气体报警状态机
 *
 * 两个独立状态机：
 *   1. 门报警：开门超过 DOOR_ALARM_SEC 秒 → 触发 ASRPRO 语音 "door"
 *   2. 气体报警：检测到气体异常 → 立即触发 ASRPRO 语音 "gas"
 *
 * Alarm_Process() 为主循环统一入口。
 */

#ifndef __ALARM_H
#define __ALARM_H

#include "ch32v30x.h"

#define DOOR_ALARM_SEC  10  /* 开门报警触发秒数（引用 config.h 同名宏） */

/**
 * @brief  报警主循环处理函数
 *
 * 门报警状态机：IDLE → COUNTING → TRIGGERED（需 alarm_tick_cnt 累加计时）
 * 气体报警状态机：IDLE ↔ ALARMING（Gas_GetState() 驱动）
 */
void Alarm_Process(void);

#endif
