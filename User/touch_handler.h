/**
 * @file    touch_handler.h
 * @brief   触摸屏输入处理器 — 设定温度 ± 按钮逻辑
 *
 * 管理当前设定温度值（current_set_temp，范围 -5~15°C），
 * 处理触摸屏按下事件，更新 UI 显示。
 *
 * 两个输入源：
 *   1. 触摸屏按钮（+ / -）— Touch_Process() 检测按压坐标
 *   2. ASRPRO 语音 / WiFi 云指令 — Touch_SetTemp() 直接设定
 */

#ifndef __TOUCH_HANDLER_H
#define __TOUCH_HANDLER_H

#include "ch32v30x.h"

/**
 * @brief  触摸屏按钮检测与处理（主循环调用）
 *
 * 检测 − 按钮和 + 按钮的触摸事件，更新 current_set_temp。
 * 仅在触摸从"未按下"→"按下"的上升沿触发（防重复触发）。
 */
void  Touch_Process(void);

/**
 * @brief  获取当前设定温度
 * @return 设定温度（°C），范围 -5 ~ 15
 */
int8_t Touch_GetSetTemp(void);

/**
 * @brief  直接设定温度值（外部来源：ASRPRO 语音 / WiFi 云指令）
 * @param  val  目标温度值，自动钳位到 [-5, 15]
 */
void  Touch_SetTemp(int8_t val);

#endif
