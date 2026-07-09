/**
 * @file    gpio.c
 * @brief   应用层 GPIO 控制 — 总初始化入口与继电器/灯光控制实现
 */

#include "gpio.h"
#include "led.h"
#include "ir.h"
#include "tft_ili9341.h"
#include "dht11.h"
#include "timer.h"
#include "xpt2046.h"
#include "gas_sensor.h"
#include "esp01s.h"

/* ── 内部控制引脚定义 ── */
#define TEC_PORT        GPIOA
#define TEC_PIN         GPIO_Pin_10       /* PA10 → TEC 制冷继电器（高电平吸合） */

#define EXTLIGHT_PORT   GPIOB
#define EXTLIGHT_PIN    GPIO_Pin_0        /* PB0 → 外接门灯（高电平点亮） */

/**
 * @brief  通用 GPIO 输出初始化（复用代码）
 * @param  port  目标 GPIO 端口
 * @param  pin   目标引脚
 */
static void GPIO_OutInit(GPIO_TypeDef *port, uint16_t pin)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin   = pin;
    g.GPIO_Mode  = GPIO_Mode_Out_PP;      /* 推挽输出 */
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(port, &g);
}

/**
 * @brief  所有 GPIO 模块统一初始化
 *
 * 初始化顺序及原因：
 *   1. LED_Init()          — 指示灯最早可用，便于调试
 *   2. IR_EXTI_Init()     — 门传感器 EXTI 中断，先配置好避免丢失事件
 *   3. TFT_GPIO_Init()    — 屏幕初始化，后续 UI 绘制依赖
 *   4. DHT11_Init()       — 温湿度传感器 GPIO
 *   5. TIM2_Init()        — 1 秒周期定时器（驱动各模块计时）
 *   6. Touch_GPIO_Init()  — 触摸屏 GPIO
 *   7. ESP01S_GPIO_Init() — WiFi 模块 USART3
 *   8. TEC + 外接灯引脚
 *   9. Gas_DO_Init()      — 气体传感器
 *   10. 安全默认：TEC=关, 灯=关
 */
void GPIO_All_Init(void)
{
    /* ── 各硬件外设模块 GPIO 初始化 ── */
    LED_Init();
    IR_EXTI_Init();
    TFT_GPIO_Init();
    DHT11_Init();
    TIM2_Init();
    Touch_GPIO_Init();
    ESP01S_GPIO_Init();

    /* ── 应用控制类引脚 ── */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    GPIO_OutInit(TEC_PORT,      TEC_PIN);       /* PA10 — TEC 继电器 */
    GPIO_OutInit(EXTLIGHT_PORT, EXTLIGHT_PIN);  /* PB0  — 外接门灯 */

    Gas_DO_Init();                              /* 气体传感器（PB1 上拉输入） */

    /* ── 安全默认状态 ── */
    TEC_Set(0);       /* TEC 默认关闭 */
    ExtLight_Set(0);  /* 外接灯默认关闭 */
}

/**
 * @brief  TEC 半导体制冷片继电器控制
 * @param  on  1 = 继电器吸合（TEC 制冷），0 = 断开
 */
void TEC_Set(uint8_t on)
{
    if (on)
        GPIO_SetBits(TEC_PORT, TEC_PIN);      /* PA10 高 → 继电器吸合 */
    else
        GPIO_ResetBits(TEC_PORT, TEC_PIN);    /* PA10 低 → 继电器断开 */
}

/**
 * @brief  外接门灯控制
 * @param  on  1 = 点亮，0 = 熄灭
 */
void ExtLight_Set(uint8_t on)
{
    if (on)
        GPIO_SetBits(EXTLIGHT_PORT, EXTLIGHT_PIN);    /* PB0 高 → 点亮 */
    else
        GPIO_ResetBits(EXTLIGHT_PORT, EXTLIGHT_PIN);  /* PB0 低 → 熄灭 */
}
