/**
 * @file    led.h
 * @brief   LED 指示灯驱动 — 引脚定义与 API
 *
 * 硬件连接：PA7 → LED（高电平点亮）
 */

#ifndef __LED_H
#define __LED_H

#include "ch32v30x.h"

#define LED_PIN     GPIO_Pin_7   /* LED 引脚：PA7 */
#define LED_PORT    GPIOA        /* LED 端口：GPIOA */

void LED_Init(void);             /* 初始化 PA7 为推挽输出，默认熄灭 */
void LED_On(void);               /* 点亮 LED */
void LED_Off(void);              /* 熄灭 LED */

#endif
