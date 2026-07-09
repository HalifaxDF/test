/**
 * @file    temperature.c
 * @brief   温度处理实现
 *
 * 从 DHT11 读取温度，过滤异常值，变化时更新 TFT 屏幕上的冷仓卡片温度显示。
 */

#include "temperature.h"
#include "ui_layout.h"
#include "dht11.h"
#include "timer.h"

static uint8_t last_temp   = 0;       /* 上次有效温度值         */
static uint8_t first_valid = 0;       /* 是否已获得过有效值      */

/**
 * @brief  温度处理主循环
 *
 * 执行条件：tick_1s_raised == 1（1 秒事件发生）
 *
 * 异常过滤：
 *   - DHT11 返回值 <10 或 >50 → 丢弃（可能是读取错误或传感器异常）
 *   - 与上次值相同且非首次 → 不刷新 UI（节省 SPI 带宽）
 */
void Temperature_Process(void)
{
    uint8_t t;

    /* 非 1 秒事件 → 跳过 */
    if (tick_1s_raised == 0) return;

    /* 读取 DHT11 温度并校验范围 */
    t = DHT11_Read_Temp();
    if (t < 10 || t > 50) return;   /* 超出有效范围，可能是读取失败（返回 0）或异常 */

    /* 值与上次相同 → 不刷新 UI */
    if (t == last_temp && first_valid) return;

    /* 首次有效值或值变化 → 更新 */
    first_valid = 1;
    last_temp   = t;
    UI_ShowCardTemp(UI_CARD_X, t, 1);   /* 仅更新冷仓卡片（左侧卡片） */
}

/**
 * @brief  获取最近一次有效温度值
 */
uint8_t Temperature_GetValue(void)
{
    return last_temp;
}
