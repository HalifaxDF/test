/**
 * @file    fridge_ctrl.c
 * @brief   冰箱制冷控制实现 — 带滞回区间的 TEC 开关
 *
 * 滞回控制逻辑：
 *
 *   实际温度 ≥ 设定温度 ────────────────→ TEC ON  (需要制冷)
 *   实际温度 ≤ 设定温度 - TEC_HYST(3°C) ──→ TEC OFF (足够冷了)
 *
 *   例如设定 5°C，TEC_HYST=3：
 *     温度 ≥ 5°C → 制冷开启
 *     温度 ≤ 2°C → 制冷关闭
 *     温度在 2~5°C → 维持当前状态不变
 *
 * 优化：仅在 s_tec_on 变化时调用 TEC_Set()，避免每帧都写 GPIO。
 * s_prev_tec_on 初始为 0xFF（与 0 和 1 都不同），确保上电首次强制同步。
 */

#include "fridge_ctrl.h"
#include "gpio.h"
#include "config.h"

static uint8_t s_tec_on      = 0;     /* 当前 TEC 目标状态 */
static uint8_t s_prev_tec_on = 0xFF;  /* 上次写入 GPIO 的状态（0xFF 强制首次同步） */

/**
 * @brief  冰箱控制初始化
 *
 * 关闭 TEC 继电器，重置状态变量。
 */
void Fridge_Init(void)
{
    s_tec_on      = 0;
    s_prev_tec_on = 0xFF;    /* 下次 Process 必然触发一次 GPIO 写 */
    TEC_Set(0);              /* 安全默认：制冷关闭 */
}

/**
 * @brief  制冷滞回控制主循环
 * @param  set_temp     用户设定温度
 * @param  actual_temp  当前实际温度
 *
 * 决策表：
 *   实际 ≥ 设定      → TEC ON
 *   实际 ≤ 设定-HYST  → TEC OFF
 *   在区间内          → 维持当前
 */
void Fridge_Process(int8_t set_temp, uint8_t actual_temp)
{
    int8_t tec_off_temp = set_temp - TEC_HYST;   /* 关闭阈值 = 设定温度 - 滞回温差 */

    /* ── 滞回判断 ── */
    if ((int8_t)actual_temp >= set_temp)
    {
        s_tec_on = 1;   /* 温度过高 → 需要制冷 */
    }
    else if ((int8_t)actual_temp <= tec_off_temp)
    {
        s_tec_on = 0;   /* 温度已够低 → 停止制冷 */
    }
    /* else: 在滞回区间内，保持当前状态不变 */

    /* ── 仅在状态变化时操作 GPIO（减少冗余写入） ── */
    if (s_tec_on != s_prev_tec_on)
    {
        s_prev_tec_on = s_tec_on;
        TEC_Set(s_tec_on);   /* PA10 高/低 → 继电器吸合/断开 */
    }
}
