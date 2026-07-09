/**
 * @file    gas_sensor.c
 * @brief   MQ-5 可燃气体传感器驱动实现
 *
 * 硬件连接：PB1 → MQ-5 DO（数字输出）
 *   - DO = 高电平 → 正常（无气体泄漏）
 *   - DO = 低电平 → 报警（检测到可燃气体超过阈值）
 *
 * 工作流程：
 *   1. 上电预热 5 秒（GAS_STATE_INIT）— 期间不报警
 *   2. 预热完成后进入正常检测（GAS_STATE_NORMAL）
 *   3. 检测到 DO 低电平 → 立即切换为 GAS_STATE_ALARM
 *   4. 状态变化时更新 UI 色块和文字
 */

#include "gas_sensor.h"
#include "ui_layout.h"
#include "timer.h"
#include "debug.h"
#include "config.h"

/* ── 引脚定义 ── */
#define GAS_DO_PORT     GPIOB
#define GAS_DO_PIN      GPIO_Pin_1        /* PB1 → MQ-5 DO */

#define GAS_ALARM_LEVEL 0                 /* DO 有效报警信号为低电平（MQ-5：报警时拉低） */

/* ── 模块静态状态 ── */
static volatile uint8_t  s_state       = GAS_STATE_INIT;    /* 当前状态 */
static uint8_t  s_warmup_cnt  = 0;                          /* 预热秒数 */
static uint8_t  s_last_steady = 1;                          /* 上次稳定 DO 值（默认高=正常） */

/**
 * @brief  MQ-5 DO 引脚初始化（PB1 上拉输入）
 *
 * 上拉输入：未报警时 DO 被外部上拉为高，MCU 读到 1；
 * 报警时 MQ-5 内部拉低 DO，MCU 读到 0。
 */
void Gas_DO_Init(void)
{
    GPIO_InitTypeDef g;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    g.GPIO_Pin   = GAS_DO_PIN;
    g.GPIO_Mode  = GPIO_Mode_IPU;        /* 上拉输入 */
    GPIO_Init(GAS_DO_PORT, &g);
    printf("[GAS] Init OK: PB1=IPU\r\n");
}

/**
 * @brief  获取当前气体状态
 */
uint8_t Gas_GetState(void)
{
    return s_state;
}

/**
 * @brief  气体传感器主循环处理
 *
 * ── 预热阶段 ──
 *   每 1 秒累加 s_warmup_cnt，达 GAS_WARMUP_SEC 秒后切换为 NORMAL。
 *   仅读取 tick_1s_raised（不修改），标志消费由 Tick_Process 统一管理。
 *
 * ── 正常检测阶段 ──
 *   读取 PB1 DO 电平，与上次稳定值比较：
 *     - 相同 → 无变化，直接返回
 *     - 不同 → 更新状态 + 刷新 UI + 打印日志
 *   单次检测立即触发（无去抖动），适合气体安全的快速响应需求。
 */
void Gas_Process(void)
{
    /* ── 预热阶段 ── */
    if (s_state == GAS_STATE_INIT)
    {
        if (tick_1s_raised)               /* 仅读不写 — 1 秒事件发生 */
        {
            s_warmup_cnt++;
            if (s_warmup_cnt >= GAS_WARMUP_SEC)
            {
                s_state = GAS_STATE_NORMAL;           /* 预热完成 */
                UI_UpdateGasBlock(GAS_STATE_NORMAL);  /* UI 更新为绿色 */
                printf("[GAS] Warmup done -> NORMAL\r\n");
            }
        }
        return;                           /* 预热期间不检测 */
    }

    /* ── 正常检测 ── */
    uint8_t raw   = GPIO_ReadInputDataBit(GAS_DO_PORT, GAS_DO_PIN);
    uint8_t alarm = (raw == GAS_ALARM_LEVEL) ? 1 : 0;  /* DO=低 → 报警 */

    /* 状态未变化 → 跳过 */
    if (alarm == s_last_steady)
        return;

    /* 状态变化：更新记录 + 刷新 UI */
    s_last_steady = alarm;
    s_state = alarm ? GAS_STATE_ALARM : GAS_STATE_NORMAL;
    UI_UpdateGasBlock(s_state);
    printf("[GAS] %s (DO=%d)\r\n", alarm ? "ALARM!" : "NORMAL", raw);
}
