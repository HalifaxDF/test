/**
 * @file    xpt2046.h
 * @brief   XPT2046 触摸屏驱动 — 引脚定义、命令与校准参数
 *
 * XPT2046 是一个 4 线电阻式触摸屏控制器，通过软件 SPI 与 MCU 通信。
 * 每次读取返回 12 位 ADC 值，需经校准映射到 TFT 像素坐标。
 *
 * 硬件连接：使用 GPIOE 端口
 *   PE7  = CLK   (SPI 时钟)
 *   PE9  = CS    (片选)
 *   PE11 = DIN   (MOSI — 主机发送命令)
 *   PE13 = DO    (MISO — 从机返回数据)
 *   PE15 = IRQ   (触摸中断，按下时拉低)
 */

#ifndef __XPT2046_H
#define __XPT2046_H

#include "ch32v30x.h"

/* ── 触摸引脚定义 ── */
#define T_CLK_PIN   GPIO_Pin_7    /* PE7  — SPI 时钟      */
#define T_CS_PIN    GPIO_Pin_9    /* PE9  — 片选（低有效） */
#define T_DIN_PIN   GPIO_Pin_11   /* PE11 — MOSI 数据输出  */
#define T_DO_PIN    GPIO_Pin_13   /* PE13 — MISO 数据输入  */
#define T_IRQ_PIN   GPIO_Pin_15   /* PE15 — 触摸中断信号   */
#define T_PORT      GPIOE

/* ── XPT2046 读命令（控制字节） ──
 * 格式：bit7=1(起始位), bit6-4=通道选择, bit3=12位模式, bit2=差分, bit1-0=掉电模式
 */
#define CMD_READ_X  0xD0   /* X+ 通道，12 位，差分模式，参考电压开 */
#define CMD_READ_Y  0x90   /* Y+ 通道，12 位，差分模式，参考电压开 */

/* ── 触摸屏校准参数 ──
 * 每个屏幕的 ADC 原始值范围不同，需通过实际测量确定以下边界值。
 * 当前校准：X_MIN/X_MAX 对应 Y 轴 ADC 值，Y_MIN/Y_MAX 对应 X 轴 ADC 值
 * （注意 XPT2046 的 X/Y 与屏幕 X/Y 的对应关系可能交叉）
 */
#define X_MIN       125    /* AD_Y 最小值（对应屏幕最右边）  */
#define X_MAX       1897   /* AD_Y 最大值（对应屏幕最左边）  */
#define Y_MIN       166    /* AD_X 最小值（对应屏幕最下边）  */
#define Y_MAX       1908   /* AD_X 最大值（对应屏幕最上边）  */
#define SCREEN_W    240    /* TFT 屏幕宽度（像素）            */
#define SCREEN_H    320    /* TFT 屏幕高度（像素）            */

/* ── 公共 API ── */

/**
 * @brief  触摸屏 GPIO 初始化（CLK/CS/DIN 推挽输出，DO 浮空输入，IRQ 上拉输入）
 */
void    Touch_GPIO_Init(void);

/**
 * @brief  获取触摸点像素坐标（含 ADC 读取、均值滤波、线性映射）
 * @param  px  输出：屏幕 X 坐标（0~239）
 * @param  py  输出：屏幕 Y 坐标（0~319）
 * @return 1 = 检测到触摸且有有效坐标，0 = 未检测到触摸
 */
uint8_t Touch_Get_Pixel(uint16_t *px, uint16_t *py);

#endif
