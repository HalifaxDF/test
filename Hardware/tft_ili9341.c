/**
 * @file    tft_ili9341.c
 * @brief   ILI9341 TFT 液晶屏驱动实现 — 软件 SPI + 显示函数
 *
 * 软件 SPI 时钟约 3~5 MHz（受 GPIO 翻转速度和 Delay 影响）。
 * 关键优化：TFT_BulkWrite16 在 CS 保持低电平期间连续发送大量 16 位颜色数据，
 * 避免每次写入都拉高/拉低 CS 的开销，大幅提升清屏和填充矩形的速度。
 *
 * 坐标约定：
 *   - ILI9341 物理 Y 轴方向与逻辑方向相反 → 所有绘图函数内部做 Y 翻转
 *   - y_rev = TFT_H - 1 - y
 */

#include "tft_ili9341.h"
#include "font.h"

/* ── GPIO 引脚宏（仅模块内可见） ── */
#define TFT_PORT      GPIOA
#define TFT_CS_PIN    GPIO_Pin_0   /* PA0 — 片选（低有效）    */
#define TFT_RST_PIN   GPIO_Pin_1   /* PA1 — 复位（低有效）    */
#define TFT_DC_PIN    GPIO_Pin_2   /* PA2 — 数据/命令（1=数据）*/
#define TFT_SCK_PIN   GPIO_Pin_3   /* PA3 — SPI 时钟          */
#define TFT_MOSI_PIN  GPIO_Pin_4   /* PA4 — SPI 数据输出      */
#define TFT_LED_PIN   GPIO_Pin_5   /* PA5 — 背光（高电平点亮） */

/* ── GPIO 操作宏 ── */
#define TFT_CS_LOW()    GPIO_ResetBits(TFT_PORT, TFT_CS_PIN)    /* CS 拉低（选中） */
#define TFT_CS_HIGH()   GPIO_SetBits(TFT_PORT, TFT_CS_PIN)      /* CS 拉高（释放） */
#define TFT_RST_LOW()   GPIO_ResetBits(TFT_PORT, TFT_RST_PIN)   /* 复位拉低        */
#define TFT_RST_HIGH()  GPIO_SetBits(TFT_PORT, TFT_RST_PIN)     /* 复位释放        */
#define TFT_DC_LOW()    GPIO_ResetBits(TFT_PORT, TFT_DC_PIN)    /* DC=0 → 命令     */
#define TFT_DC_HIGH()   GPIO_SetBits(TFT_PORT, TFT_DC_PIN)      /* DC=1 → 数据     */
#define TFT_SCK_LOW()   GPIO_ResetBits(TFT_PORT, TFT_SCK_PIN)   /* 时钟低          */
#define TFT_SCK_HIGH()  GPIO_SetBits(TFT_PORT, TFT_SCK_PIN)     /* 时钟高          */
#define TFT_MOSI_LOW()  GPIO_ResetBits(TFT_PORT, TFT_MOSI_PIN)  /* MOSI 写 0       */
#define TFT_MOSI_HIGH() GPIO_SetBits(TFT_PORT, TFT_MOSI_PIN)    /* MOSI 写 1       */
#define TFT_LED_ON()    GPIO_SetBits(TFT_PORT, TFT_LED_PIN)     /* 背光开          */

/**
 * @brief  软件 SPI 发送一个字节（MSB-first）
 *
 * 时序：每个位先拉低 SCK → 设置 MOSI → 拉高 SCK（ILI9341 在上升沿采样）
 *
 * @param  dat  要发送的字节
 */
static void SPI_SendByte(uint8_t dat)
{
    uint8_t i;
    for (i = 0; i < 8; i++)
    {
        TFT_SCK_LOW();                  /* SCK 下降沿：准备数据 */
        if (dat & 0x80) TFT_MOSI_HIGH();/* 取最高位 */
        else            TFT_MOSI_LOW();
        dat <<= 1;                      /* 左移准备下一位 */
        TFT_SCK_HIGH();                 /* SCK 上升沿：ILI9341 采样 */
    }
}

/**
 * @brief  写 8 位命令（DC=0, CS 自动控制）
 * @param  cmd  ILI9341 命令字节
 */
static void TFT_WriteCmd(uint8_t cmd)
{
    TFT_CS_LOW();           /* CS 拉低 */
    TFT_DC_LOW();           /* DC=0 → 命令模式 */
    SPI_SendByte(cmd);
    TFT_CS_HIGH();          /* CS 拉高 */
}

/**
 * @brief  写 8 位数据（DC=1, CS 自动控制）
 * @param  dat  数据字节
 */
static void TFT_WriteData(uint8_t dat)
{
    TFT_CS_LOW();
    TFT_DC_HIGH();          /* DC=1 → 数据模式 */
    SPI_SendByte(dat);
    TFT_CS_HIGH();
}

/**
 * @brief  写 16 位颜色数据（分两次发送，每次拉 CS）
 *
 * 适用场景：单点绘制等非连续写入。大批量写入请用 TFT_BulkWrite16。
 *
 * @param  dat  16 位 RGB565 颜色值
 */
static void TFT_WriteData16(uint16_t dat)
{
    TFT_CS_LOW();
    TFT_DC_HIGH();
    SPI_SendByte(dat >> 8);     /* 高字节先发 */
    SPI_SendByte(dat & 0xFF);   /* 低字节后发 */
    TFT_CS_HIGH();
}

/**
 * @brief  连续批量写入 16 位颜色数据（CS 保持低电平）
 *
 * 【性能关键】调用前需已通过 TFT_SetWindow 设置好显示窗口并发出 0x2C 命令。
 * 调用后需手动拉高 CS（TFT_CS_HIGH）。
 *
 * @param  color  要填充的 16 位 RGB565 颜色
 * @param  count  要写入的像素个数
 */
static void TFT_BulkWrite16(uint16_t color, uint32_t count)
{
    uint8_t hi = color >> 8;    /* 颜色高字节（不变） */
    uint8_t lo = color & 0xFF;  /* 颜色低字节（不变） */
    TFT_DC_HIGH();              /* DC=1 → 数据模式 */
    while (count--) {
        SPI_SendByte(hi);       /* 每个像素 2 字节 */
        SPI_SendByte(lo);
    }
}

/**
 * @brief  设置显示窗口并发出 0x2C 写内存命令
 *
 * ILI9341 在收到 0x2C（Memory Write）命令后，随后写入的颜色数据
 * 会自动按窗口范围逐行填充。
 *
 * @param  x1, y1  窗口左上角
 * @param  x2, y2  窗口右下角
 */
static void TFT_SetWindow(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)
{
    TFT_WriteCmd(0x2A);         /* 列地址设置 */
    TFT_WriteData16(x1);
    TFT_WriteData16(x2);

    TFT_WriteCmd(0x2B);         /* 行地址设置 */
    TFT_WriteData16(y1);
    TFT_WriteData16(y2);

    TFT_WriteCmd(0x2C);         /* 写内存命令 */
}

/**
 * @brief  画一个像素点
 * @param  x       X 坐标（0~239）
 * @param  y       Y 坐标（0~319，内部自动翻转）
 * @param  color   16 位 RGB565 颜色
 */
void TFT_DrawPoint(uint16_t x, uint16_t y, uint16_t color)
{
    /* Y 轴翻转：ILI9341 原点在左下角，逻辑原点在左上角 */
    uint16_t y_rev = TFT_H - 1 - y;
    if (x >= TFT_W || y_rev >= TFT_H) return;  /* 边界检查 */

    TFT_SetWindow(x, y_rev, x, y_rev);
    TFT_WriteData16(color);
}

/**
 * @brief  清屏（全屏填充单色）
 *
 * 优化：利用 TFT_BulkWrite16 + CS 保持低电平，一次传输 TFT_W×TFT_H 个像素。
 *
 * @param  color  填充颜色
 */
void TFT_Clear(uint16_t color)
{
    TFT_SetWindow(0, 0, TFT_W - 1, TFT_H - 1);
    TFT_CS_LOW();
    TFT_BulkWrite16(color, (uint32_t)TFT_W * TFT_H);
    TFT_CS_HIGH();
}

/**
 * @brief  填充矩形区域
 *
 * 优化：与 TFT_Clear 相同机制，仅填充指定区域。
 *
 * @param  x, y   矩形左上角坐标
 * @param  w      宽度（像素）
 * @param  h      高度（像素）
 * @param  color  填充颜色
 */
void TFT_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if (w == 0 || h == 0) return;   /* 空矩形，跳过 */

    uint16_t y_rev = TFT_H - 1 - y;  /* Y 轴翻转 */
    TFT_SetWindow(x, y_rev, x + w - 1, y_rev + h - 1);
    TFT_CS_LOW();
    TFT_BulkWrite16(color, (uint32_t)w * h);
    TFT_CS_HIGH();
}

/**
 * @brief  屏幕 GPIO + 驱动初始化
 *
 * 流程：
 *   1. GPIOA 全部 TFT 引脚配置为推挽输出 50MHz
 *   2. 硬件复位（RST 拉低/拉高各 100ms）
 *   3. 发送 ILI9341 初始化命令序列：
 *      0x11 — Sleep Out（唤醒）
 *      0x36 — Memory Access Control（0x00 = 默认方向）
 *      0x3A — Pixel Format（0x55 = 16 位 RGB565）
 *      0x29 — Display On
 *   4. 开启背光
 *   5. 清屏为白色
 */
void TFT_GPIO_Init(void)
{
    GPIO_InitTypeDef g;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    /* 所有 TFT 引脚配置为推挽输出 */
    g.GPIO_Pin   = TFT_CS_PIN | TFT_RST_PIN | TFT_DC_PIN
                 | TFT_SCK_PIN | TFT_MOSI_PIN | TFT_LED_PIN;
    g.GPIO_Mode  = GPIO_Mode_Out_PP;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(TFT_PORT, &g);

    /* ── 硬件复位 ── */
    TFT_RST_LOW();
    Delay_Ms(100);
    TFT_RST_HIGH();
    Delay_Ms(100);

    /* ── 驱动初始化命令序列 ── */
    TFT_WriteCmd(0x11); Delay_Ms(120);   /* Sleep Out + 等待 */
    TFT_WriteCmd(0x36); TFT_WriteData(0x00);  /* MADCTL：不翻转 */
    TFT_WriteCmd(0x3A); TFT_WriteData(0x55);  /* 16 位 RGB565 格式 */

    /* ── 显示开启 ── */
    TFT_WriteCmd(0x29); Delay_Ms(50);    /* Display On */

    TFT_LED_ON();                         /* 背光开启 */
    TFT_Clear(WHITE);                     /* 初始白色背景 */
}

/**
 * @brief  显示单个 16×24 数字（0~9）
 *
 * 使用 NUM_FONT 字库，逐行扫描绘制黑色前景像素。
 *
 * @param  x, y  左上角坐标
 * @param  num   数字 0~9
 */
void TFT_ShowSimpleNum(uint16_t x, uint16_t y, uint8_t num)
{
    uint8_t row, bit, bh, bl;
    if (num > 9) return;

    for (row = 0; row < 24; row++)
    {
        bh = NUM_FONT[num][row * 2];       /* 高位字节（左边 8 列） */
        bl = NUM_FONT[num][row * 2 + 1];   /* 低位字节（右边 8 列） */
        for (bit = 0; bit < 8; bit++)
            if (bh & (0x80 >> bit))
                TFT_DrawPoint(x + bit, y + row, BLACK);
        for (bit = 0; bit < 8; bit++)
            if (bl & (0x80 >> bit))
                TFT_DrawPoint(x + 8 + bit, y + row, BLACK);
    }
}

/**
 * @brief  显示单个 16×24 符号（+ 或 -）
 * @param  x, y  左上角坐标
 * @param  sym   0 = '+'，1 = '-'
 */
void TFT_ShowSymbol(uint16_t x, uint16_t y, uint8_t sym)
{
    uint8_t row, bit, bh, bl;
    if (sym >= 2) return;

    for (row = 0; row < 24; row++)
    {
        bh = SYM_FONT[sym][row * 2];
        bl = SYM_FONT[sym][row * 2 + 1];
        for (bit = 0; bit < 8; bit++)
            if (bh & (0x80 >> bit))
                TFT_DrawPoint(x + bit, y + row, BLACK);
        for (bit = 0; bit < 8; bit++)
            if (bl & (0x80 >> bit))
                TFT_DrawPoint(x + 8 + bit, y + row, BLACK);
    }
}

/**
 * @brief  显示 ℃ 度符号（24×24）
 * @param  x, y  左上角坐标
 */
void TFT_ShowDegree(uint16_t x, uint16_t y)
{
    uint8_t row, bit, b0, b1, b2;
    for (row = 0; row < 24; row++)
    {
        b0 = DEGREE_FONT[0][row * 3];
        b1 = DEGREE_FONT[0][row * 3 + 1];
        b2 = DEGREE_FONT[0][row * 3 + 2];
        for (bit = 0; bit < 8; bit++)
            if (b0 & (0x80 >> bit))
                TFT_DrawPoint(x + bit, y + row, BLACK);
        for (bit = 0; bit < 8; bit++)
            if (b1 & (0x80 >> bit))
                TFT_DrawPoint(x + 8 + bit, y + row, BLACK);
        for (bit = 0; bit < 8; bit++)
            if (b2 & (0x80 >> bit))
                TFT_DrawPoint(x + 16 + bit, y + row, BLACK);
    }
}

/**
 * @brief  显示单个 24×24 汉字
 * @param  x, y   左上角坐标
 * @param  chnIdx 汉字在 CHN_FONT 中的索引（0~25）
 */
void TFT_ShowChinese(uint16_t x, uint16_t y, uint8_t chnIdx)
{
    uint8_t row, bit;
    uint8_t b0, b1, b2;

    for (row = 0; row < 24; row++)
    {
        b0 = CHN_FONT[chnIdx][row * 3];       /* 第 1 字节（左 8 列）  */
        b1 = CHN_FONT[chnIdx][row * 3 + 1];   /* 第 2 字节（中 8 列）  */
        b2 = CHN_FONT[chnIdx][row * 3 + 2];   /* 第 3 字节（右 8 列）  */

        /* 逐位检查，前景像素（bit=1）用黑色绘制 */
        for (bit = 0; bit < 8; bit++)
            if (b0 & (0x80 >> bit))
                TFT_DrawPoint(x + bit, y + row, BLACK);
        for (bit = 0; bit < 8; bit++)
            if (b1 & (0x80 >> bit))
                TFT_DrawPoint(x + 8 + bit, y + row, BLACK);
        for (bit = 0; bit < 8; bit++)
            if (b2 & (0x80 >> bit))
                TFT_DrawPoint(x + 16 + bit, y + row, BLACK);
    }
}

/**
 * @brief  显示一串汉字（水平排列）
 * @param  x, y  起始坐标
 * @param  str   汉字索引数组（每个 uint8_t 对应 CHN_FONT 中的一个汉字）
 * @param  len   汉字个数
 */
void TFT_ShowStrChinese(uint16_t x, uint16_t y, const uint8_t *str, uint8_t len)
{
    uint8_t i;
    for (i = 0; i < len; i++)
    {
        TFT_ShowChinese(x, y, str[i]);
        x += 24;   /* 每个汉字 24 像素宽，向右递进 */
    }
}
