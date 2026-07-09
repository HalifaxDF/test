/**
 * @file    led.c
 * @brief   LED 指示灯驱动实现
 */

#include "led.h"

/**
 * @brief  LED 初始化：PA7 推挽输出，默认熄灭
 */
void LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = LED_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_PORT, &GPIO_InitStructure);

    LED_Off();  /* 初始化后默认熄灭 */
}

/**
 * @brief  点亮 LED（PA7 输出高电平）
 *
 * LED 为共地接法：MCU 引脚 → LED → 限流电阻 → GND
 * 高电平 = 点亮，低电平 = 熄灭
 */
void LED_On(void)
{
    GPIO_SetBits(LED_PORT, LED_PIN);
}

/**
 * @brief  熄灭 LED（PA7 输出低电平）
 */
void LED_Off(void)
{
    GPIO_ResetBits(LED_PORT, LED_PIN);
}
