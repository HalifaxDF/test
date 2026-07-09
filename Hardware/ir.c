/**
 * @file    ir.c
 * @brief   红外门传感器驱动 — EXTI 中断 + 软件去抖动
 *
 * 红外对射传感器检测冷仓门开关：
 *   门关闭 → 红外光束未遮挡 → OUT = 低电平
 *   门打开 → 红外光束被遮挡 → OUT = 高电平
 *
 * 核心设计：
 *   - EXTI 中断（双沿触发）检测电平跳变，即时控制 LED 和外接门灯
 *   - IR_ReadState() 提供软件去抖动后的稳定状态，供业务逻辑使用
 */

#include "ir.h"
#include "led.h"
#include "gpio.h"

/* ── 私有静态状态 ── */
static volatile uint8_t ir_last_state = 0;     /* 上次 EXTI 中断看到的原始电平 */

/* ── 软件去抖动 ── */
#define IR_DEBOUNCE     8                       /* 需连续 N 次读到相同值才更新稳定态 */
static uint8_t  ir_debounce_cnt = 0;            /* 去抖计数 */
static uint8_t  ir_stable_state = 0;            /* 稳定后的门状态（0=关, 1=开） */

/**
 * @brief  红外传感器 GPIO 初始化（仅上拉输入，无中断）
 *
 * 此函数用于简单轮询场景；完整初始化请使用 IR_EXTI_Init()。
 */
void IR_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    GPIO_InitStructure.GPIO_Pin  = IR_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU; /* 上拉输入：默认高电平 */
    GPIO_Init(IR_PORT, &GPIO_InitStructure);
}

/**
 * @brief  红外 EXTI 中断初始化（完整版）
 *
 * 配置流程：
 *   1. 使能 GPIOA + AFIO 时钟
 *   2. PA6 配置为上拉输入
 *   3. PA6 映射到 EXTI 线 6（GPIO_EXTILineConfig）
 *   4. EXTI 线 6：双沿中断触发（上升沿 + 下降沿）
 *   5. NVIC 使能 EXTI9_5_IRQn，优先级 0-0（最高）
 *   6. 上电同步：读取当前门状态并立即控制灯光
 */
void IR_EXTI_Init(void)
{
    GPIO_InitTypeDef  GPIO_InitStructure;
    EXTI_InitTypeDef  EXTI_InitStructure;
    NVIC_InitTypeDef  NVIC_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_AFIO, ENABLE);

    /* PA6 上拉输入 */
    GPIO_InitStructure.GPIO_Pin  = IR_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(IR_PORT, &GPIO_InitStructure);

    /* 将 PA6 映射到 EXTI 线 6 */
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOA, GPIO_PinSource6);

    /* EXTI 线 6：双沿触发（上升沿 → 开门，下降沿 → 关门） */
    EXTI_InitStructure.EXTI_Line    = EXTI_Line6;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising_Falling;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    /* NVIC 使能 EXTI9_5 中断（PA6 属于 EXTI 线 6，在 EXTI9_5 组内） */
    NVIC_InitStructure.NVIC_IRQChannel                   = EXTI9_5_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;  /* 最高抢占优先级 */
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0;  /* 最高子优先级 */
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    /* 上电时同步一次当前门状态并立即控制灯光 */
    ir_last_state   = GPIO_ReadInputDataBit(IR_PORT, IR_PIN);
    ir_stable_state = ir_last_state;
    ir_debounce_cnt = 0;
    if (ir_last_state) {
        LED_On();          /* 门已开 → 点亮 LED */
        ExtLight_Set(1);   /* 门已开 → 点亮外接门灯 */
    } else {
        LED_Off();
        ExtLight_Set(0);
    }
}

/**
 * @brief  EXTI9_5 中断服务函数
 *
 * 触发条件：PA6 引脚电平上升沿（开门）或下降沿（关门）
 * 处理逻辑：读当前电平 → 与上次比较 → 变化时立即控制灯光
 *
 * @note  使用 WCH 快速中断约定（硬件自动保存/恢复寄存器）
 */
void EXTI9_5_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));

void EXTI9_5_IRQHandler(void)
{
    if (EXTI_GetITStatus(EXTI_Line6) != RESET)
    {
        EXTI_ClearITPendingBit(EXTI_Line6);   /* 清除 EXTI 线 6 挂起标志 */

        /* 读取当前引脚电平并比较 */
        uint8_t state = GPIO_ReadInputDataBit(IR_PORT, IR_PIN);
        if (state != ir_last_state)
        {
            ir_last_state = state;            /* 记录最新原始值 */

            /* 即时控制灯光 — 不等待去抖动 */
            if (state) {
                LED_On();                     /* 开门 → 点亮 LED */
                ExtLight_Set(1);              /* 开门 → 点亮外接门灯 */
            } else {
                LED_Off();                    /* 关门 → 熄灭 LED */
                ExtLight_Set(0);              /* 关门 → 熄灭外接门灯 */
            }
        }
    }
}

/**
 * @brief  读取门状态（带去抖动）
 *
 * 去抖动机制：
 *   - 每次调用读取 GPIO 当前电平
 *   - 若与稳定态相同 → 清零计数器
 *   - 若不同 → 计数 +1，达阈值才切换稳定态
 *   - 主循环约 10ms 一次，阈值 8 → 约 50~80ms 去抖窗口
 *
 * @return 0 = 门关，1 = 门开（稳定态）
 */
uint8_t IR_ReadState(void)
{
    uint8_t raw = GPIO_ReadInputDataBit(IR_PORT, IR_PIN);

    /* 与当前稳定态一致 → 无需去抖 */
    if (raw == ir_stable_state) {
        ir_debounce_cnt = 0;
        return ir_stable_state;
    }

    /* 不一致 → 累加计数，达阈值才切换 */
    ir_debounce_cnt++;
    if (ir_debounce_cnt >= IR_DEBOUNCE) {
        ir_debounce_cnt = 0;
        ir_stable_state = raw;      /* 状态切换 */
    }
    return ir_stable_state;
}
