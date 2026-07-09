/**
 * @file    touch_handler.c
 * @brief   触摸屏输入处理器实现
 *
 * 设定温度范围：-5 ~ 15°C（由 config.h 的 SET_TEMP_MIN/MAX 定义）
 * 上下电初始值：5°C
 *
 * 按钮区域（由 ui_layout.h 定义）：
 *   − 按钮：UI_BTN_LEFT_X ~ UI_BTN_LEFT_X + UI_BTN_W
 *   + 按钮：UI_BTN_RIGHT_X ~ UI_BTN_RIGHT_X + UI_BTN_W
 *   按钮 Y 区间：UI_SET_BTN_Y ~ UI_SET_BTN_Y + UI_SET_BTN_H
 */

#include "touch_handler.h"
#include "ui_layout.h"
#include "xpt2046.h"

static int8_t  current_set_temp = 5;      /* 默认设定温度 5°C，范围 [-5, 15] */
static uint8_t last_touched    = 0;       /* 上一帧触摸状态（1=按下, 0=未按） */

/**
 * @brief  触摸屏按钮处理主循环
 *
 * 在触摸"未按 → 按下"的上升沿触发，按下期间持续不重复触发。
 *
 * − 按钮（左边）：current_set_temp > -5 时减 1，更新 UI
 * + 按钮（右边）：current_set_temp < 15 时加 1，更新 UI
 */
void Touch_Process(void)
{
    uint16_t px, py;
    uint8_t touched = Touch_Get_Pixel(&px, &py);  /* 获取触摸坐标 */

    /* 仅在上升沿（未按 → 按下）触发，防重复 */
    if (touched && !last_touched)
    {
        /* ── − 按钮（左边 y=156） ── */
        if (px >= UI_BTN_LEFT_X && px <= UI_BTN_LEFT_X + UI_BTN_W &&
            py >= UI_SET_BTN_Y  && py <= UI_SET_BTN_Y + UI_SET_BTN_H)
        {
            if (current_set_temp > -5)           /* 下限 -5°C */
            {
                current_set_temp--;
                UI_ShowSetTemp(current_set_temp); /* 刷新 UI 显示 */
            }
        }
        /* ── + 按钮（右边 y=156） ── */
        else if (px >= UI_BTN_RIGHT_X && px <= UI_BTN_RIGHT_X + UI_BTN_W &&
                 py >= UI_SET_BTN_Y   && py <= UI_SET_BTN_Y + UI_SET_BTN_H)
        {
            if (current_set_temp < 15)           /* 上限 15°C */
            {
                current_set_temp++;
                UI_ShowSetTemp(current_set_temp);
            }
        }
    }
    last_touched = touched;  /* 记录本帧触摸状态 */
}

/**
 * @brief  获取当前设定温度
 */
int8_t Touch_GetSetTemp(void)
{
    return current_set_temp;
}

/**
 * @brief  直接设定温度（带边界钳位）
 *
 * 用于 ASRPRO 语音输入和 WiFi 云指令下发：
 *   - 自动钳位到 [-5, 15] 范围
 *   - 自动刷新 UI 显示
 *
 * @param  val  目标值，超出范围自动裁剪
 */
void Touch_SetTemp(int8_t val)
{
    if (val < -5)  val = -5;    /* 钳位下限 */
    if (val > 15)  val = 15;    /* 钳位上界 */
    current_set_temp = val;
    UI_ShowSetTemp(current_set_temp);
}
