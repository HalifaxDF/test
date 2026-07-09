/**
 * @file    main.c
 * @brief   智能冰箱控制系统 — 主程序入口
 *
 * 系统架构（主循环调用顺序）：
 *   while(1):
 *     1. Tick_Process()       — 集中分发 ISR 时间标志
 *     2. Door_Process()       — 门状态读取 + UI 刷新
 *     3. Alarm_Process()      — 门/气体报警状态机
 *     4. Touch_Process()      — 触摸屏按钮检测
 *     5. Gas_Process()        — 气体传感器状态更新
 *     6. Temperature_Process()— DHT11 温度读取 + UI 刷新
 *     7. Fridge_Process()     — TEC 制冷滞回控制
 *     8. ASRPRO_Process()     — 语音识别数据处理
 *     9. WiFi_Process()       — WiFi/MQTT 通信
 *
 * 硬件资源：
 *   - MCU:       CH32V307 (RISC-V, 96MHz)
 *   - 显示:      ILI9341 TFT 240×320 (软件 SPI, GPIOA)
 *   - 触摸:      XPT2046 (软件 SPI, GPIOE)
 *   - 温度:      DHT11 (单总线, PA8)
 *   - 红外门:    对射传感器 (PA6, EXTI6)
 *   - 气体:      MQ-5 可燃气体 (PB1, DO 数字输出)
 *   - 制冷:      TEC 半导体制冷片 (PA10, 继电器)
 *   - 灯光:      LED (PA7) + 外接门灯 (PB0)
 *   - WiFi:      ESP-01S (USART3, AT 指令)
 *   - 语音:      ASRPRO (UART4, 9600bps)
 *   - 定时器:    TIM2 (1Hz)
 */

#include "ch32v30x.h"
#include "debug.h"
#include "timer.h"
#include "gpio.h"
#include "ui_layout.h"
#include "touch_handler.h"
#include "temperature.h"
#include "door_monitor.h"
#include "fridge_ctrl.h"
#include "gas_sensor.h"
#include "wifi_ctrl.h"
#include "alarm.h"
#include "asrpro.h"

/**
 * @brief  程序入口
 *
 * 初始化顺序：
 *   1. 延时函数初始化（SysTick 校准）
 *   2. 调试串口初始化（USART1, 115200）
 *   3. 所有 GPIO 外设初始化（TFT/触摸/传感器/WiFi/定时器等）
 *   4. ASRPRO 语音模块初始化（UART4）
 *   5. 冰箱控制状态初始化
 *   6. 静态 UI 绘制（标题、卡片、按钮、状态区）
 *   7. 进入主循环
 */
int main(void)
{
    /* ── 系统初始化 ── */
    Delay_Init();                      /* SysTick 延时校准 */
    USART_Printf_Init(115200);         /* 调试串口 USART1 */
    printf("\r\n\r\n=== Fridge Boot ===\r\n");

    /* ── 硬件外设初始化 ── */
    GPIO_All_Init();                   /* LED/红外/TFT/DHT11/TIM2/触摸/ESP01S/TEC/灯/气体 */
    ASRPRO_Init();                     /* 语音模块 UART4 */

    /* ── 应用初始化 ── */
    Fridge_Init();                     /* TEC 关闭，状态重置 */
    UI_DrawStatic();                   /* 绘制静态 UI（一次性） */

    /* ── 主循环 ──
     * 调用顺序经过设计：
     *   Tick_Process 必须最先调用 → 统一处理 ISR 时间标志
     *   Alarm_Process 在 Door_Process 之后 → 使用最新的门状态
     *   Temperature_Process 在 Gas_Process 之后 → 不影响时序
     *   Fridge_Process 在 Touch_Process 和 Temperature_Process 之后 → 使用最新设定和实际温
     */
    while (1)
    {
        Tick_Process();                /* ★ 集中分发 ISR 时间标志（必须首行） */

        Door_Process();                /* 门状态 → 更新 UI */
        Alarm_Process();               /* 门/气体报警状态机 */
        Touch_Process();               /* 触摸按钮 → 更新设定温度 */
        Gas_Process();                 /* 气体传感器状态更新 */
        Temperature_Process();         /* DHT11 温度读取 + 冷仓卡片 UI 刷新 */

        Fridge_Process(Touch_GetSetTemp(),      /* 设定温度 */
                       Temperature_GetValue());  /* 实际温度 */

        ASRPRO_Process();              /* 语音识别数据解析 */
        WiFi_Process();                /* WiFi/MQTT 通信（内部包含长延时） */
    }
}
