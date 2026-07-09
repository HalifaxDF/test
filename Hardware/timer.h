/**
 * @file    timer.h
 * @brief   TIM2 1 秒定时器 — 标志位声明与集中管理 API
 *
 * TIM2 配置为 1 秒周期溢出，ISR 中设置以下标志：
 *   - time_1s_flag    — 通用 1 秒标志（温度读取、气体检测等）
 *   - wifi_1s_flag    — WiFi 上报专用 1 秒标志
 *   - alarm_tick_cnt  — 报警累加计数器（每 1 秒 +1，供门报警计时）
 *
 * 集中管理设计：
 *   ISR 中仅置位 volatile 标志（不做任何业务逻辑）。
 *   Tick_Process() 在主循环首行调用，将 ISR 标志"消费"为单帧有效标志：
 *     - tick_1s_raised  — 当前帧 1 秒事件是否发生（只读）
 *     - tick_wifi_raised — 当前帧 WiFi 事件是否发生（只读）
 *
 * 优势：防止主循环慢时漏掉 ISR 标志；各模块无需手动清除 volatile 变量。
 */

#ifndef __TIMER_H
#define __TIMER_H

#include "ch32v30x.h"

/* ── ISR 直接操作的 volatile 标志（各模块不可直接清零） ── */
extern volatile uint8_t time_1s_flag;    /* TIM2 ISR 每秒置 1          */
extern volatile uint8_t wifi_1s_flag;    /* TIM2 ISR 每秒置 1（WiFi）  */
extern volatile uint8_t alarm_tick_cnt;  /* 报警累加秒计数器（0~255）  */

/* ── 集中管理的单帧标志（各模块只读） ── */
extern uint8_t tick_1s_raised;           /* 当前帧 1 秒事件发生 */
extern uint8_t tick_wifi_raised;         /* 当前帧 WiFi 上报事件发生 */

/**
 * @brief  TIM2 初始化：96M/9600/10000 = 1Hz
 *
 * 时钟树：SYSCLK = 96MHz, APB1 = 48MHz, TIM2_CLK = 2×APB1 = 96MHz
 * 预分频 9600 → 计数频率 10kHz
 * 周期 10000 → 溢出频率 1Hz（每秒一次中断）
 */
void TIM2_Init(void);

/**
 * @brief  集中标志处理（主循环每帧首行调用）
 *
 * 将 ISR 设置的 volatile 标志"消费"为单帧有效的 tick_*_raised 标志，
 * 确保各模块在本帧内多次读取都得到一致结果。
 */
void Tick_Process(void);

#endif
