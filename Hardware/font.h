/**
 * @file    font.h
 * @brief   字库数据声明 — 数字、符号、摄氏度符号、中文字库
 *
 * 字库格式：
 *   - 逐行式（row-major），每行从上到下排列
 *   - 顺向扫描（先高字节后低字节，每个字节内 MSB→LSB）
 *   - 阴码（bit=1 → 画前景色，bit=0 → 不画/背景色）
 *
 * 汉字索引表（CHN_FONT 数组下标）：
 *   冷 0  仓 1  温 2  度 3  暖 4  读 5  取 6  中 7  一 8
 *   二 9  三 10 档 11 智 12 能 13 冰 14 箱 15 门 16 状 17
 *   态 18 设 19 定 20 气 21 体 22 正 23 异 24 常 25
 */

#ifndef __FONT_H
#define __FONT_H

#include "stdint.h"

/* ── 16×24 数字 0~9，每个数字 48 字节（24 行 × 2 字节/行） ── */
extern const uint8_t NUM_FONT[10][48];

/* ── 16×24 符号：0='+', 1='-'，每个 48 字节 ── */
extern const uint8_t SYM_FONT[2][48];

/* ── 24×24 符号：℃（1 个），72 字节（24 行 × 3 字节/行） ── */
extern const uint8_t DEGREE_FONT[1][72];

/* ── 24×24 中文字库：26 个汉字，每个 72 字节 ── */
extern const uint8_t CHN_FONT[26][72];

#endif
