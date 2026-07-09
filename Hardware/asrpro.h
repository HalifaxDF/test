/**
 * @file    asrpro.h
 * @brief   ASRPRO 语音识别模块驱动 — UART4 通信接口
 *
 * ASRPRO 是一款离线语音识别模块，通过 UART4 与 MCU 通信：
 *   - MCU 可发送语音播报指令（如 "door"、"gas"）
 *   - ASRPRO 可上报语音识别的温度设定值（BCD 编码）
 *
 * 硬件连接：
 *   PC10 (UART4_TX) → ASRPRO PA3 (RX)
 *   PC11 (UART4_RX) → ASRPRO PA2 (TX)
 *
 * 通信参数：9600-8-N-1
 */

#ifndef __ASRPRO_H
#define __ASRPRO_H

#include "ch32v30x.h"

#define ASR_USART   UART4   /* ASRPRO 使用 UART4 通信 */

/**
 * @brief  ASRPRO 初始化：GPIO + UART4 + NVIC 中断
 */
void ASRPRO_Init(void);

/**
 * @brief  发送字符串指令到 ASRPRO（阻塞发送）
 * @param  s  要发送的字符串（以 '\0' 结尾）
 */
void ASRPRO_SendStr(const char *s);

/**
 * @brief  ASRPRO 数据处理（主循环调用）
 *
 * 从环形缓冲区读取 ASRPRO 上报的 BCD 温度数据并解析：
 *   0x00~0x15 → 正温度 0~15°C
 *   0x21~0x25 → 负温度 -1~-5°C
 *
 * 解析结果直接通过 Touch_SetTemp() 更新当前设定温度。
 */
void ASRPRO_Process(void);

#endif
