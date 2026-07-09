/**
 * @file    timer.c
 * @brief   TIM2 1 秒定时器 — 初始化、ISR 与集中标志分发
 *
 * TIM2 作为系统心跳，产生 1Hz 中断驱动各模块的周期性任务。
 * ISR 中仅置位标志、累加计数器，不做任何耗时业务逻辑。
 */

#include "timer.h"

/* ── ISR 置位的 volatile 标志 ── */
volatile uint8_t time_1s_flag   = 0;  /* TIM2 ISR 每秒置 1                   */
volatile uint8_t wifi_1s_flag   = 0;  /* TIM2 ISR 每秒置 1（WiFi 上报同步）  */
volatile uint8_t alarm_tick_cnt = 0;  /* 报警秒累加器（供 Alarm_Process 消费）*/

/* ── 集中分发的单帧标志（Tick_Process 设置，各模块只读） ── */
uint8_t tick_1s_raised  = 0;
uint8_t tick_wifi_raised = 0;

/**
 * @brief  TIM2 初始化 — 1Hz 周期溢出
 *
 * 时钟计算：
 *   SYSCLK = 96MHz
 *   HCLK   = 96MHz  （AHB 预分频 = 1）
 *   APB1   = 48MHz  （APB1 预分频 = 2）
 *   TIM2_CLK = 2 × APB1 = 96MHz  （APB1 预分频 ≠ 1 时定时器时钟翻倍）
 *
 *   TIM2 计数频率 = 96MHz / 9600     = 10 kHz
 *   TIM2 溢出频率 = 10kHz  / 10000   = 1 Hz
 *
 * NVIC 优先级：抢占 2, 子 2（中等优先级）
 */
void TIM2_Init(void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStruct;
    NVIC_InitTypeDef NVIC_InitStruct;

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

    /* 自动重载值 = 10000-1，预分频 = 9600-1 */
    TIM_TimeBaseStruct.TIM_Period        = 10000 - 1;
    TIM_TimeBaseStruct.TIM_Prescaler     = 9600 - 1;
    TIM_TimeBaseStruct.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStruct.TIM_CounterMode   = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStruct);

    TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);  /* 使能更新中断 */

    /* NVIC — TIM2 中断 */
    NVIC_InitStruct.NVIC_IRQChannel                   = TIM2_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStruct.NVIC_IRQChannelSubPriority        = 2;
    NVIC_InitStruct.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStruct);

    TIM_Cmd(TIM2, ENABLE);  /* 启动定时器 */
}

/**
 * @brief  TIM2 中断服务函数（每秒触发一次）
 *
 * ISR 中仅做三件事：
 *   1. 清除更新中断标志
 *   2. 置位 time_1s_flag 和 wifi_1s_flag
 *   3. 累加 alarm_tick_cnt（0~255 循环防溢出）
 *
 * @note  使用 WCH 快速中断约定
 */
void TIM2_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));

void TIM2_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET)
    {
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);

        time_1s_flag  = 1;  /* 通用 1 秒到 */
        wifi_1s_flag  = 1;  /* WiFi 上报 1 秒到 */

        /* alarm_tick_cnt 每秒累加：主循环慢时也不会丢失计时 */
        if (alarm_tick_cnt < 255)
            alarm_tick_cnt++;
    }
}

/**
 * @brief  集中标志分发（主循环每帧首行调用）
 *
 * 处理逻辑：
 *   1. 若 time_1s_flag 被 ISR 置位 → 清零它，设 tick_1s_raised = 1
 *      否则 → tick_1s_raised = 0
 *   2. 对 wifi_1s_flag / tick_wifi_raised 同理
 *
 * 这样设计的好处：
 *   - 各模块只读 tick_*_raised，不需要关心 ISR 标志的生命周期
 *   - 同一帧内多次读取 tick_*_raised 得到一致值
 *   - ISR 标志的清除时机由 Tick_Process 统一控制
 */
void Tick_Process(void)
{
    /* ── 通用 1 秒事件 ── */
    if (time_1s_flag)
    {
        time_1s_flag    = 0;   /* 消费 ISR 标志 */
        tick_1s_raised  = 1;   /* 单帧有效 */
    }
    else
    {
        tick_1s_raised = 0;
    }

    /* ── WiFi 上报事件 ── */
    if (wifi_1s_flag)
    {
        wifi_1s_flag     = 0;   /* 消费 ISR 标志 */
        tick_wifi_raised = 1;   /* 单帧有效 */
    }
    else
    {
        tick_wifi_raised = 0;
    }
}
