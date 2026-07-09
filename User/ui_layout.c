/**
 * @file    ui_layout.c
 * @brief   UI 布局实现 — 屏幕各元素的绘制与刷新
 *
 * 设计原则：
 *   - 静态元素（标题栏、卡片框架、分隔线、按钮、门/气体区域）
 *     在 UI_DrawStatic() 中一次性绘制，上电后不再刷新
 *   - 动态元素（温度数值、门状态色块、气体状态色块/文字）
 *     在各 Process 函数中按需刷新，且自带 last_* 去重避免冗余 SPI 传输
 *
 * 汉字字符串通过索引数组引用 CHN_FONT（见 font.h）：
 *   冷 0 仓 1 温 2 度 3 暖 4 读 5 取 6 中 7 一 8
 *   二 9 三 10 档 11 智 12 能 13 冰 14 箱 15
 *   门 16 状 17 态 18 设 19 定 20 气 21 体 22 正 23 异 24 常 25
 */

#include "ui_layout.h"
#include "tft_ili9341.h"
#include "font.h"

/* ── 汉字字符串定义（索引数组） ── */
static const uint8_t cold_str[]       = {0, 1, 2, 3};         /* "冷仓温度" */
static const uint8_t set_str[]        = {19, 20, 2, 3};       /* "设定温度" */
static const uint8_t read_str[]       = {5, 6, 7};            /* "读取中"   */
static const uint8_t title_str[]      = {12, 13, 14, 15};     /* "智能冰箱" */
static const uint8_t door_label_str[] = {1, 16, 17, 18};      /* "仓门状态" */
static const uint8_t set_label_str[]  = {19, 20};             /* "设定"     */

/* ── 气体状态字符串 ── */
static const uint8_t gas_reading_str[] = {21, 22, 5, 6};      /* "气体读取" */
static const uint8_t gas_normal_str[]  = {21, 22, 23, 25};    /* "气体正常" */
static const uint8_t gas_abnormal_str[]= {21, 22, 24, 25};    /* "气体异常" */

/* ── 布局常量（模块内部） ── */
#define CARD_H        105       /* 卡片高度                    */
#define CARD_Y        38        /* 卡片 Y 起点                 */
#define CARD_TITLE_H  26        /* 卡片标题栏高度               */
#define TEMP_X_OFF    24        /* 温度数字 X 偏移（卡片内）    */
#define TEMP_Y_OFF    (CARD_Y + CARD_TITLE_H + 14)  /* 温度数字 Y 坐标 */
#define DIV_Y         148       /* 分隔线 Y                    */

/* ── 门状态区域 ── */
#define DOOR_BLOCK_X  10
#define DOOR_BLOCK_Y  200
#define DOOR_BLOCK_W  220
#define DOOR_BLOCK_H  52
#define DOOR_HALF_W   106       /* 色块宽度 = 文字宽度 */

/* ── 气体状态区域 ── */
#define BLOCK_GAP     4         /* 色块与文字的间距 */
#define GAS_BLOCK_X   DOOR_BLOCK_X
#define GAS_BLOCK_Y   (DOOR_BLOCK_Y + DOOR_BLOCK_H + 4)   /* 200+52+4=256 */
#define GAS_BLOCK_W   DOOR_BLOCK_W
#define GAS_BLOCK_H   52

/* ── 去重缓存 ── */
static uint8_t last_door_open = 0xFF;   /* 上次门状态（0xFF 强制首次刷新） */
static uint8_t last_gas_state = 0xFF;   /* 上次气体状态 */

/* ════════════════════════════════════════════════════════════
 *  静态绘制函数
 * ════════════════════════════════════════════════════════════ */

/**
 * @brief  标题栏（顶部 30px，深蓝底 + 白线底边 + 标题文字）
 */
static void Draw_Header(void)
{
    TFT_FillRect(0, 0, TFT_W, 30, CLR_HEADER);            /* 深蓝底色 */
    TFT_FillRect(0, 28, TFT_W, 2, WHITE);                 /* 白线底边 */
    TFT_ShowStrChinese(72, 3, title_str, 4);               /* "智能冰箱" 居中 */
}

/**
 * @brief  分隔线（浅蓝色 2px 横线）
 */
static void Draw_Divider(void)
{
    TFT_FillRect(8, DIV_Y, TFT_W - 16, 2, CLR_HEADER);
}

/**
 * @brief  通用温度卡片框架
 *
 * 绘制阴影 + 底色 + 圆角边框 + 标题栏。
 *
 * @param  x, y    卡片左上角
 * @param  bg      卡片底色
 * @param  accent  标题栏强调色
 * @param  title   标题汉字索引数组
 * @param  len     标题汉字个数
 */
static void Draw_TempCard(uint16_t x, uint16_t y,
                          uint16_t bg, uint16_t accent,
                          const uint8_t *title, uint8_t len)
{
    TFT_DrawShadow(x + 2, y + 2, UI_CARD_W, CARD_H, CLR_CARD_SHADOW);  /* 阴影偏移 2px */
    TFT_FillRect(x, y, UI_CARD_W, CARD_H, bg);                         /* 卡片底色 */
    TFT_DrawRoundRect(x, y, UI_CARD_W, CARD_H, accent);                /* 圆角边框 */
    TFT_FillRect(x + 1, y + 1, UI_CARD_W - 2, CARD_TITLE_H, accent);   /* 标题栏 */
    TFT_ShowStrChinese(x + 8, y + 3, title, len);                       /* 标题文字 */
}

/**
 * @brief  门状态区（左色块 + 右"仓门状态"文字）
 *
 * 左右各占一半宽度（106px），中间 4px 间距。
 * 左半色块初始为灰色（门关），文字右侧固定显示"仓门状态"。
 */
static void Draw_DoorArea(void)
{
    uint16_t lx = DOOR_BLOCK_X + 2;
    uint16_t ly = DOOR_BLOCK_Y + 2;
    uint16_t lw = DOOR_HALF_W;
    uint16_t lh = DOOR_BLOCK_H - 4;
    uint16_t rx = lx + lw + BLOCK_GAP;         /* 右半部分 X 起点 */

    /* 外框 */
    TFT_FillRect(DOOR_BLOCK_X, DOOR_BLOCK_Y, DOOR_BLOCK_W, DOOR_BLOCK_H, WHITE);
    TFT_DrawRoundRect(DOOR_BLOCK_X, DOOR_BLOCK_Y, DOOR_BLOCK_W, DOOR_BLOCK_H, CLR_HEADER);

    /* 左半：门状态色块（初始灰色 = 门关） */
    TFT_FillRect(lx, ly, lw, lh, GRAY);
    TFT_DrawRoundRect(lx, ly, lw, lh, DARKGRAY);

    /* 右半："仓门状态" 文字 */
    TFT_FillRect(rx + 2, ly + 2, lw - 4, lh - 4, CLR_BAR_BG);
    TFT_DrawRoundRect(rx, ly, lw, lh, CLR_HEADER);
    TFT_ShowStrChinese(rx + 4, ly + 12, door_label_str, 4);
}

/**
 * @brief  底部空白区（气体块下方到屏幕底，白色填充）
 */
static void Draw_BottomClear(void)
{
    uint16_t by = GAS_BLOCK_Y + GAS_BLOCK_H + 4;   /* 气体块下方开始 */
    TFT_FillRect(0, by, TFT_W, TFT_H - by, WHITE);
}

/**
 * @brief  设定温度按钮区（− / 设定 / +）
 *
 * 三个元素水平排列：
 *   - 左边 − 按钮（60px 宽，灰色，带减号符号）
 *   - 中间 "设定" 标签（静态文字，不随温度变化）
 *   - 右边 + 按钮（60px 宽，灰色，带加号符号）
 *
 * 上电一次性绘制，后续仅温度数字刷新（UI_ShowSetTemp）。
 */
static void Draw_SetTempButtons(void)
{
    uint16_t by = UI_SET_BTN_Y;

    /* 左 − 按钮 */
    TFT_FillRect(UI_BTN_LEFT_X, by, UI_BTN_W, UI_SET_BTN_H, CLR_BTN_SET);
    TFT_DrawRect(UI_BTN_LEFT_X, by, UI_BTN_W, UI_SET_BTN_H, CLR_BTN_SET_BD);
    TFT_ShowSymbol(UI_BTN_LEFT_X + 22, by + 6, 1);   /* 1 = '-' */

    /* 右 + 按钮 */
    TFT_FillRect(UI_BTN_RIGHT_X, by, UI_BTN_W, UI_SET_BTN_H, CLR_BTN_SET);
    TFT_DrawRect(UI_BTN_RIGHT_X, by, UI_BTN_W, UI_SET_BTN_H, CLR_BTN_SET_BD);
    TFT_ShowSymbol(UI_BTN_RIGHT_X + 22, by + 6, 0);   /* 0 = '+' */

    /* 中间 "设定" 标签 */
    TFT_ShowStrChinese(96, by + 6, set_label_str, 2);
}

/**
 * @brief  气体状态区域（左色块 + 右文字）
 *
 * 布局与门状态区相同。初始显示灰色 + "气体读取"（预热中）。
 */
static void Draw_GasArea(void)
{
    uint16_t lx = GAS_BLOCK_X + 2;
    uint16_t ly = GAS_BLOCK_Y + 2;
    uint16_t lw = DOOR_HALF_W;
    uint16_t lh = GAS_BLOCK_H - 4;
    uint16_t rx = lx + lw + BLOCK_GAP;

    /* 外框 */
    TFT_FillRect(GAS_BLOCK_X, GAS_BLOCK_Y, GAS_BLOCK_W, GAS_BLOCK_H, WHITE);
    TFT_DrawRoundRect(GAS_BLOCK_X, GAS_BLOCK_Y, GAS_BLOCK_W, GAS_BLOCK_H, CLR_HEADER);

    /* 左半：色块（灰色 = 预热中） */
    TFT_FillRect(lx, ly, lw, lh, GRAY);
    TFT_DrawRoundRect(lx, ly, lw, lh, DARKGRAY);

    /* 右半：初始文字 "气体读取" */
    TFT_FillRect(rx + 2, ly + 2, lw - 4, lh - 4, CLR_BAR_BG);
    TFT_DrawRoundRect(rx, ly, lw, lh, CLR_HEADER);
    TFT_ShowStrChinese(rx + 4, ly + 12, gas_reading_str, 4);
}

/* ════════════════════════════════════════════════════════════
 *  动态刷新函数
 * ════════════════════════════════════════════════════════════ */

/**
 * @brief  显示卡片温度（含 ± 号、数字、℃）
 *
 * 先清除温度显示区域（FillRect 白色），再绘制：
 *   - 正温度：+xx℃
 *   - 负数：  -xx℃
 *   - show_temp=0：显示"读取中"
 *
 * @param  card_x     卡片 X 坐标
 * @param  temp       温度值
 * @param  show_temp  是否显示温度数字
 */
void UI_ShowCardTemp(uint16_t card_x, uint8_t temp, uint8_t show_temp)
{
    /* 清除显示区域（用卡片底色填充） */
    uint16_t bg = (card_x < 120) ? CLR_COLD_BG : CLR_SET_BG;
    TFT_FillRect(card_x + 4, TEMP_Y_OFF - 4, UI_CARD_W - 8, 56, bg);

    if (!show_temp)
    {
        /* 显示"读取中" */
        TFT_ShowStrChinese(card_x + TEMP_X_OFF, TEMP_Y_OFF + 10, read_str, 3);
        return;
    }

    uint16_t tx = card_x + TEMP_X_OFF;
    uint16_t ty = TEMP_Y_OFF + 10;

    TFT_ShowSymbol(tx, ty, 0);              /* '+' 号 */
    if (temp >= 10) TFT_ShowSimpleNum(tx + 16, ty, temp / 10);  /* 十位 */
    TFT_ShowSimpleNum(tx + 32, ty, temp % 10);                   /* 个位 */
    TFT_ShowDegree(tx + 48, ty);                                 /* ℃   */
}

/**
 * @brief  显示设定温度（右卡片，支持负数）
 *
 * 负数显示 − 号（索引 1），正数显示 + 号（索引 0）。
 * 绝对值 ≥10 时显示十位数字。
 *
 * @param  temp  设定温度（-5 ~ 15°C）
 */
void UI_ShowSetTemp(int8_t temp)
{
    uint16_t card_x = UI_CARD_R_X;

    /* 清除显示区域 */
    TFT_FillRect(card_x + 4, TEMP_Y_OFF - 4, UI_CARD_W - 8, 56, CLR_SET_BG);

    uint16_t tx = card_x + TEMP_X_OFF;
    uint16_t ty = TEMP_Y_OFF + 10;
    uint8_t  absv;

    if (temp < 0)
    {
        TFT_ShowSymbol(tx, ty, 1);          /* '−' 号 */
        absv = (uint8_t)(-temp);
    }
    else
    {
        TFT_ShowSymbol(tx, ty, 0);          /* '+' 号 */
        absv = (uint8_t)temp;
    }
    tx += 16;                               /* 跳过符号占宽 */

    if (absv >= 10) TFT_ShowSimpleNum(tx, ty, absv / 10);     /* 十位 */
    TFT_ShowSimpleNum(tx + 16, ty, absv % 10);                 /* 个位 */
    TFT_ShowDegree(tx + 32, ty);                               /* ℃   */
}

/**
 * @brief  更新冷区门状态色块
 *
 * 仅在 open 值与上次不同时刷新（去重优化）。
 * 门开 → 黄色，门关 → 灰色。
 *
 * @param  open  0 = 门关，1 = 门开
 */
void UI_UpdateColdDoorBlock(uint8_t open)
{
    if (open == last_door_open) return;   /* 未变化 → 不刷新 */
    last_door_open = open;

    uint16_t lx = DOOR_BLOCK_X + 2;
    uint16_t ly = DOOR_BLOCK_Y + 2;
    uint16_t lw = DOOR_HALF_W;
    uint16_t lh = DOOR_BLOCK_H - 4;
    uint16_t color = open ? YELLOW : GRAY;   /* 开门=黄，关门=灰 */

    TFT_FillRect(lx, ly, lw, lh, color);
    TFT_DrawRoundRect(lx, ly, lw, lh, DARKGRAY);
}

/**
 * @brief  更新气体状态色块与文字
 *
 * 根据状态选择颜色和文字：
 *   GAS_STATE_INIT(0)    → 灰色 + "气体读取"
 *   GAS_STATE_NORMAL(1)  → 绿色 + "气体正常"
 *   GAS_STATE_ALARM(2)   → 冰蓝色 + "气体异常"
 *
 * 仅在状态变化时刷新（去重优化）。
 *
 * @param  state  气体状态（0/1/2）
 */
void UI_UpdateGasBlock(uint8_t state)
{
    if (state == last_gas_state) return;  /* 未变化 → 不刷新 */
    last_gas_state = state;

    uint16_t lx = GAS_BLOCK_X + 2;
    uint16_t ly = GAS_BLOCK_Y + 2;
    uint16_t lw = DOOR_HALF_W;
    uint16_t lh = GAS_BLOCK_H - 4;
    uint16_t rx = lx + lw + BLOCK_GAP;

    /* 根据状态选择颜色和文字 */
    uint16_t color;
    const uint8_t *text;
    uint8_t len;

    switch (state)
    {
    case 0: /* 预热中 */
        color = GRAY;
        text  = gas_reading_str;
        len   = 4;
        break;
    case 1: /* 正常 */
        color = GREEN;
        text  = gas_normal_str;
        len   = 4;
        break;
    case 2: /* 异常报警 */
        color = CLR_GAS_ALARM;
        text  = gas_abnormal_str;
        len   = 4;
        break;
    default:
        return;
    }

    /* 更新左半色块 */
    TFT_FillRect(lx, ly, lw, lh, color);
    TFT_DrawRoundRect(lx, ly, lw, lh, DARKGRAY);

    /* 更新右半文字 */
    TFT_FillRect(rx + 2, ly + 2, lw - 4, lh - 4, CLR_BAR_BG);
    TFT_DrawRoundRect(rx, ly, lw, lh, CLR_HEADER);
    TFT_ShowStrChinese(rx + 4, ly + 12, text, len);
}

/* ════════════════════════════════════════════════════════════
 *  总绘制入口
 * ════════════════════════════════════════════════════════════ */

/**
 * @brief  绘制所有静态界面（上电时调用一次）
 *
 * 绘制顺序：
 *   1. 清屏（白色背景）
 *   2. 标题栏
 *   3. 左、右两个温度卡片（框架 + 初始温度显示）
 *   4. 分隔线
 *   5. 设定温度 ± 按钮（含"设定"标签）
 *   6. 门状态区
 *   7. 气体状态区
 *   8. 底部空白
 *
 * 后续仅动态区域（温度数字、门色块、气体色块）按需刷新。
 */
void UI_DrawStatic(void)
{
    TFT_Clear(WHITE);              /* 白色背景 */

    Draw_Header();                 /* 标题栏 */
    Draw_TempCard(UI_CARD_X,   CARD_Y, CLR_COLD_BG, CLR_COLD_ACC, cold_str, 4); /* 冷仓卡片 */
    Draw_TempCard(UI_CARD_R_X, CARD_Y, CLR_SET_BG,  CLR_SET_ACC,  set_str,  4); /* 设定卡片 */

    /* 初始温度值 */
    UI_ShowCardTemp(UI_CARD_X, 0, 0);   /* 冷仓卡片显示 "读取中" */
    UI_ShowSetTemp(5);                   /* 设定温度默认 5°C */

    Draw_Divider();                /* 分隔线 */
    Draw_SetTempButtons();         /* 设定温度按钮 */
    Draw_DoorArea();               /* 门状态区 */
    Draw_GasArea();                /* 气体状态区 */
    Draw_BottomClear();            /* 底部空白 */
}
