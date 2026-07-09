/**
 * @file    door_monitor.c
 * @brief   门状态监控实现
 *
 * 灯光控制已由 IR EXTI 中断即时处理（ir.c 的 EXTI9_5_IRQHandler），
 * 此处仅负责将稳定后的门状态刷新到 TFT 屏幕的 UI 色块。
 */

#include "door_monitor.h"
#include "ui_layout.h"
#include "ir.h"

/**
 * @brief  门状态监控主循环处理
 *
 * 调用 IR_ReadState() → 获取去抖动后的门状态
 * 调用 UI_UpdateColdDoorBlock() → 更新屏幕上的门状态色块（仅状态变化时刷新）
 */
void Door_Process(void)
{
    uint8_t door_open = IR_ReadState();
    UI_UpdateColdDoorBlock(door_open);  /* 内部有 last_door_open 去重，避免无谓刷新 */
}
