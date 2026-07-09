/**
 * @file    gpio.h
 * @brief   应用层 GPIO 控制 — 统一切换入口与继电器/灯光控制 API
 *
 * GPIO_All_Init() 是所有硬件外设初始化的总入口，
 * 依次初始化：LED、红外（EXTI）、TFT、DHT11、TIM2、触摸屏、ESP01S、
 * TEC 继电器、外接门灯、气体传感器。
 */

#ifndef __GPIO_H
#define __GPIO_H

#include "ch32v30x.h"

/**
 * @brief  初始化所有 GPIO（硬件外设模块 + 应用控制引脚）
 *
 * 调用顺序经过设计：
 *   先初始化各外设模块的 GPIO/UART/TIM，
 *   再初始化 TEC 继电器和门灯等控制引脚，
 *   最后确保 TEC 关闭、外接灯关闭（安全默认状态）。
 */
void GPIO_All_Init(void);

/**
 * @brief  TEC 半导体制冷片继电器控制
 * @param  on  1 = 继电器吸合（TEC 制冷开启），0 = 继电器断开（停止制冷）
 *
 * 硬件：PA10 → TEC 继电器控制端
 */
void TEC_Set(uint8_t on);

/**
 * @brief  外接门灯控制
 * @param  on  1 = 点亮门灯，0 = 熄灭
 *
 * 硬件：PB0 → 外接 LED 门灯
 * 门灯逻辑：开门 → 高电平点亮；关门 → 低电平熄灭
 */
void ExtLight_Set(uint8_t on);

#endif
