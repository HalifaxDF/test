/**
 * @file    tft_ili9341.h
 * @brief   ILI9341 TFT 液晶屏驱动 — 引脚、分辨率、颜色定义
 *
 * ILI9341 是一个 240×320 像素的 TFT 液晶显示控制器。
 * 本模块通过软件 SPI（GPIO 模拟）与屏幕通信。
 *
 * 硬件连接（GPIOA 端口）：
 *   PA0 = CS   (片选)
 *   PA1 = RST  (复位)
 *   PA2 = DC   (数据/命令选择)
 *   PA3 = SCK  (SPI 时钟)
 *   PA4 = MOSI (SPI 数据)
 *   PA5 = LED  (背光控制)
 *
 * 颜色格式：RGB565（16 位），高位在前（MSB-first）
 *   RRRRR GGGGGG BBBBB
 */

#ifndef __TFT_ILI9341_H
#define __TFT_ILI9341_H

#include "ch32v30x.h"

/* ── 屏幕分辨率 ── */
#define TFT_W   240   /* 宽度（像素） */
#define TFT_H   320   /* 高度（像素） */

/* ── 基础颜色（RGB565） ── */
#define BLACK       0x0000   /* 纯黑 */
#define WHITE       0xFFFF   /* 纯白 */
#define GREEN       0x07E0   /* 绿色 */
#define YELLOW      0xFFE0   /* 黄色 */
#define GRAY        0x8410   /* 灰色 */
#define DARKGRAY    0x4208   /* 深灰 */

/* ── 应用配色方案 ── */
#define CLR_HEADER      0x2B5F   /* 标题栏：深蓝色                       */
#define CLR_COLD_BG     0xFDF8   /* 冷区卡片背景：浅桃色                  */
#define CLR_GAS_ALARM   0x5ADF   /* 气体报警色：冰蓝色                    */
#define CLR_COLD_ACC    0xD800   /* 冷区卡片强调：深红（标题栏底色）       */
#define CLR_SET_BG      0x87EC   /* 设定温度卡片背景：浅绿色              */
#define CLR_SET_ACC     0x06C0   /* 设定温度强调：深绿                    */
#define CLR_BTN_SET     0xFD80   /* 设定温度按钮：橙色                    */
#define CLR_BTN_SET_BD  0xFA20   /* 设定温度按钮边框：深橙                */
#define CLR_BAR_BG      0xD69A   /* 仓门状态条底色：暖灰                  */
#define CLR_CARD_SHADOW 0xBDF7   /* 卡片阴影：浅灰蓝                      */

/* ── 基础驱动 API ── */
void TFT_GPIO_Init(void);                                                    /* 屏幕 GPIO + 驱动初始化    */
void TFT_Clear(uint16_t color);                                              /* 全屏填充指定颜色           */
void TFT_DrawPoint(uint16_t x, uint16_t y, uint16_t color);                  /* 画单个像素                 */
void TFT_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color); /* 填充矩形             */

/* ── 汉字/数字/符号显示 API ── */
void TFT_ShowSimpleNum(uint16_t x, uint16_t y, uint8_t num);                /* 显示单个 16×24 数字 0~9 */
void TFT_ShowSymbol(uint16_t x, uint16_t y, uint8_t sym);                   /* 显示单个 16×24 符号 + -  */
void TFT_ShowDegree(uint16_t x, uint16_t y);                                /* 显示 24×24 ℃ 符号       */
void TFT_ShowChinese(uint16_t x, uint16_t y, uint8_t chnIdx);               /* 显示单个 24×24 汉字      */
void TFT_ShowStrChinese(uint16_t x, uint16_t y, const uint8_t *str, uint8_t len); /* 显示汉字串（索引数组） */

/* ── 绘图辅助 API ── */
void TFT_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);       /* 画矩形边框       */
void TFT_DrawRoundRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);   /* 画圆角矩形边框   */
void TFT_DrawShadow(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);      /* 绘制阴影效果     */

#endif
