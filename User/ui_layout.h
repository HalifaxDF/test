/**
 * @file    ui_layout.h
 * @brief   UI 布局常量与 API — 屏幕各元素位置定义
 *
 * 屏幕布局（240×320 像素）：
 *   ┌──────────────────────────────┐ y=0
 *   │  标题栏（30px 高，深蓝底）     │ y=28
 *   ├──────┬───────┤               │
 *   │ 冷仓  │ 设定  │ 温度卡片(105px)│
 *   │ 卡片  │ 卡片  │               │ y=38~143
 *   ├──────┴───┬───┤               │
 *   │  分隔线    │  (2px)           │ y=148
 *   │ −  设定  +│  (按钮 y=156)     │
 *   ├───────────┴───┤               │
 *   │  门状态区      │ (52px)        │ y=200~252
 *   │  气体状态区    │ (52px)        │ y=256~308
 *   │  底部空白       │               │
 *   └──────────────┘               │ y=320
 */

#ifndef __UI_LAYOUT_H
#define __UI_LAYOUT_H

#include "ch32v30x.h"

/* ── 卡片布局 ── */
#define UI_CARD_X     4              /* 左卡片 X                        */
#define UI_CARD_W     114            /* 卡片宽度                         */
#define UI_CARD_GAP   4              /* 左右卡片间距                     */
#define UI_CARD_R_X   (UI_CARD_X + UI_CARD_W + UI_CARD_GAP)  /* 右卡片 X */

/* ── 档位按钮（已废弃，保留兼容） ── */
#define UI_BTN_LEFT_X   10
#define UI_BTN_RIGHT_X  170
#define UI_BTN_Y        260
#define UI_BTN_W        60
#define UI_BTN_H        40

/* ── 设定温度按钮 ── */
#define UI_SET_BTN_Y    156          /* 按钮 Y 坐标（分隔线下方）        */
#define UI_SET_BTN_H    36           /* 按钮高度                         */

/**
 * @brief  绘制所有静态界面元素（上电时调用一次）
 *
 * 包含：标题栏、两个温度卡片（框架）、分隔线、
 *       设定温度 ± 按钮、门状态区、气体状态区、底部空白
 */
void UI_DrawStatic(void);

/**
 * @brief  在指定卡片上显示温度值（含 ± 号和 ℃ 符号）
 * @param  card_x     卡片 X 坐标
 * @param  temp       温度值（°C）
 * @param  show_temp  1 = 显示温度数字，0 = 显示"读取中"
 */
void UI_ShowCardTemp(uint16_t card_x, uint8_t temp, uint8_t show_temp);

/**
 * @brief  显示设定温度（右卡片，支持负数显示）
 * @param  temp  设定温度（-5 ~ 15°C）
 */
void UI_ShowSetTemp(int8_t temp);

/**
 * @brief  更新冷区门状态色块
 * @param  open  0 = 门关（灰色），1 = 门开（黄色）
 *
 * 仅在状态变化时刷新（内部有 last_door_open 去重）
 */
void UI_UpdateColdDoorBlock(uint8_t open);

/**
 * @brief  更新气体状态色块与文字
 * @param  state  GAS_STATE_INIT(0)=灰色"气体读取",
 *                GAS_STATE_NORMAL(1)=绿色"气体正常",
 *                GAS_STATE_ALARM(2)=冰蓝色"气体异常"
 *
 * 仅在状态变化时刷新（内部有 last_gas_state 去重）
 */
void UI_UpdateGasBlock(uint8_t state);

#endif
