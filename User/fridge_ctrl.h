/**
 * @file    fridge_ctrl.h
 * @brief   冰箱制冷控制 — TEC 滞回开关
 *
 * 滞回控制（Hysteresis Control）：
 *   当实际温度 ≥ 设定温度 → 开启 TEC 制冷
 *   当实际温度 ≤ 设定温度 - TEC_HYST → 关闭 TEC
 *
 * 滞回区间避免了控制器在临界点反复开关，保护继电器寿命。
 */

#ifndef __FRIDGE_CTRL_H
#define __FRIDGE_CTRL_H

#include "ch32v30x.h"

/**
 * @brief  冰箱控制初始化（关闭 TEC，重置状态）
 */
void Fridge_Init(void);

/**
 * @brief  冰箱控制主循环处理（带滞回开关）
 * @param  set_temp     用户设定目标温度（°C）
 * @param  actual_temp  当前实际温度（来自 DHT11）
 *
 * 仅在 TEC 状态变化时操作 GPIO，避免冗余写入。
 */
void Fridge_Process(int8_t set_temp, uint8_t actual_temp);

#endif
