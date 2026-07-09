/**
 * @file    tft_ui.c
 * @brief   TFT UI 辅助绘图函数 — 矩形边框、圆角矩形、阴影
 *
 * 这些函数基于 TFT_DrawPoint 逐点绘制，
 * 适用于不需要填充内部的 UI 装饰元素（边框、阴影等）。
 */

#include "tft_ili9341.h"
#include "font.h"

/**
 * @brief  画矩形边框（不填充内部）
 *
 * 沿矩形四条边逐点绘制，每边画 1 像素粗的线。
 *
 * @param  x, y   矩形左上角坐标
 * @param  w      宽度（像素）
 * @param  h      高度（像素）
 * @param  color  16 位颜色
 */
void TFT_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    uint16_t i;
    /* 上边 */
    for (i = 0; i < w; i++)
        TFT_DrawPoint(x + i, y, color);
    /* 下边 */
    for (i = 0; i < w; i++)
        TFT_DrawPoint(x + i, y + h - 1, color);
    /* 左边（跳过上下角，避免重复绘制） */
    for (i = 1; i < h - 1; i++)
        TFT_DrawPoint(x, y + i, color);
    /* 右边 */
    for (i = 1; i < h - 1; i++)
        TFT_DrawPoint(x + w - 1, y + i, color);
}

/**
 * @brief  画圆角矩形边框（简化版）
 *
 * 每条边两端缩进 2 像素，然后在 4 个角各画 1 个过渡像素，形成圆角效果。
 *
 * @param  x, y   左上角坐标
 * @param  w      宽度
 * @param  h      高度
 * @param  color  颜色
 */
void TFT_DrawRoundRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    uint16_t i;
    /* 上边（两端各缩进 2 像素） */
    for (i = 2; i < w - 2; i++)
        TFT_DrawPoint(x + i, y, color);
    /* 下边 */
    for (i = 2; i < w - 2; i++)
        TFT_DrawPoint(x + i, y + h - 1, color);
    /* 左边 */
    for (i = 2; i < h - 2; i++)
        TFT_DrawPoint(x, y + i, color);
    /* 右边 */
    for (i = 2; i < h - 2; i++)
        TFT_DrawPoint(x + w - 1, y + i, color);

    /* 4 个角的过渡像素 */
    TFT_DrawPoint(x + 1, y + 1, color);           /* 左上角 */
    TFT_DrawPoint(x + w - 2, y + 1, color);       /* 右上角 */
    TFT_DrawPoint(x + 1, y + h - 2, color);       /* 左下角 */
    TFT_DrawPoint(x + w - 2, y + h - 2, color);   /* 右下角 */
}

/**
 * @brief  绘制阴影效果（卡片右下方 2px 灰色偏移）
 *
 * 常用于给卡片增添立体感。阴影画在矩形的右侧（2px 宽）和下侧（2px 高）。
 *
 * @param  x, y   矩形左上角坐标
 * @param  w      矩形宽度
 * @param  h      矩形高度
 * @param  color  阴影颜色（通常为浅灰）
 */
void TFT_DrawShadow(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    uint16_t i;
    /* 右侧阴影线（2px 宽） */
    for (i = 0; i < h; i++) {
        TFT_DrawPoint(x + w, y + i + 1, color);
        TFT_DrawPoint(x + w + 1, y + i + 1, color);
    }
    /* 底部阴影线（2px 高） */
    for (i = 0; i < w; i++) {
        TFT_DrawPoint(x + i + 1, y + h, color);
        TFT_DrawPoint(x + i + 1, y + h + 1, color);
    }
}
