/**
 * @file    xpt2046.c
 * @brief   XPT2046 触摸屏驱动 — 软件 SPI 通信与坐标采集
 *
 * 通信协议：SPI 模式 0（CPOL=0, CPHA=0），时钟空闲低，上升沿采样。
 * XPT2046 在 CS 下降沿使能，然后 MCU 发送 1 字节命令，读取 2 字节 ADC 值（12 位有效）。
 *
 * 坐标采集策略：
 *   - 每次触摸时连续采样 5 组 X/Y ADC 值
 *   - 取算术平均以抑制噪声
 *   - 线性插值映射到 TFT 屏幕像素坐标
 */

#include "xpt2046.h"

/* ── GPIO 操作宏（仅内部使用） ── */
#define T_CLK_H()   GPIO_SetBits(T_PORT, T_CLK_PIN)       /* CLK 上升沿 */
#define T_CLK_L()   GPIO_ResetBits(T_PORT, T_CLK_PIN)     /* CLK 下降沿 */
#define T_CS_H()    GPIO_SetBits(T_PORT, T_CS_PIN)        /* CS 拉高（空闲） */
#define T_CS_L()    GPIO_ResetBits(T_PORT, T_CS_PIN)      /* CS 拉低（选中） */
#define T_DIN_H()   GPIO_SetBits(T_PORT, T_DIN_PIN)       /* MOSI 写 1 */
#define T_DIN_L()   GPIO_ResetBits(T_PORT, T_DIN_PIN)     /* MOSI 写 0 */
#define T_DO_READ() GPIO_ReadInputDataBit(T_PORT, T_DO_PIN)   /* MISO 读 */
#define T_IRQ_READ()GPIO_ReadInputDataBit(T_PORT, T_IRQ_PIN)  /* IRQ 读 */

/**
 * @brief  软件 SPI 读写一个字节（全双工）
 *
 * SPI 模式 0 时序：
 *   1. CLK 下降沿 → MCU 更新 MOSI
 *   2. 延时 1μs（满足 XPT2046 建立/保持时间）
 *   3. CLK 上升沿 → XPT2046 采样 MOSI，MCU 采样 MISO
 *   4. 延时 1μs
 *
 * @param  dat  要发送的字节
 * @return 同时接收到的字节
 */
static uint8_t Touch_SPI_ReadWriteByte(uint8_t dat)
{
    uint8_t i, recv = 0;

    for (i = 0; i < 8; i++)
    {
        T_CLK_L();                      /* 下降沿：准备数据 */
        Delay_Us(1);

        if (dat & 0x80) T_DIN_H();      /* 发送最高位 */
        else            T_DIN_L();
        dat <<= 1;                      /* 左移准备下一位 */

        T_CLK_H();                      /* 上升沿：采样 */
        Delay_Us(1);

        recv <<= 1;                     /* 左移腾出低位 */
        if (T_DO_READ()) recv |= 0x01;  /* 读取 MISO */
    }

    T_CLK_L();
    return recv;
}

/**
 * @brief  读取 XPT2046 单个通道的 12 位 ADC 值
 *
 * 流程：
 *   1. CS 拉低选中 XPT2046
 *   2. 发送 1 字节命令
 *   3. 延时后读取 2 字节（高字节 + 低字节）
 *   4. 右移 4 位去掉无效低位，取出 12 位有效数据
 *   5. CS 拉高释放
 *
 * @param  cmd  XPT2046 命令字节（CMD_READ_X 或 CMD_READ_Y）
 * @return 12 位 ADC 值（0~4095）
 */
static uint16_t Touch_Read_AD(uint8_t cmd)
{
    uint16_t ad_val = 0;

    T_CS_L();                                   /* 选中 XPT2046 */
    Delay_Us(1);

    Touch_SPI_ReadWriteByte(cmd);               /* 发送通道命令 */
    Delay_Us(1);

    ad_val  = Touch_SPI_ReadWriteByte(0x00) << 8;  /* 高字节 */
    ad_val |= Touch_SPI_ReadWriteByte(0x00);        /* 低字节 */
    ad_val >>= 4;                                   /* 右移 4 位得 12 位有效值 */

    T_CS_H();                                   /* 释放片选 */
    return ad_val;
}

/**
 * @brief  获取触摸原始坐标（5 次采样取均值）
 *
 * 先去抖判断：IRQ 脚为高（未按下）直接返回 0。
 * 检测到按下后连续采样 5 组 X/Y，取算术平均以抑制瞬态噪声。
 *
 * @param  x  输出：12 位 ADC 原始 X 坐标均值
 * @param  y  输出：12 位 ADC 原始 Y 坐标均值
 * @return 1 = 获取成功，0 = 未按下
 */
static uint8_t Touch_Get_Coordinate(uint16_t *x, uint16_t *y)
{
    uint16_t ad_x[5], ad_y[5];   /* 5 组采样缓冲区 */
    uint16_t sum_x = 0, sum_y = 0;
    uint8_t i;

    /* IRQ 高 → 未按下，直接返回 */
    if (T_IRQ_READ() != 0) return 0;

    /* 连续采样 5 组 X/Y 原始 ADC 值 */
    for (i = 0; i < 5; i++)
    {
        ad_x[i] = Touch_Read_AD(CMD_READ_X);
        ad_y[i] = Touch_Read_AD(CMD_READ_Y);
    }

    /* 累加求和 */
    for (i = 0; i < 5; i++)
    {
        sum_x += ad_x[i];
        sum_y += ad_y[i];
    }

    /* 算术平均 */
    *x = sum_x / 5;
    *y = sum_y / 5;

    return 1;
}

/**
 * @brief  触摸屏 GPIO 初始化
 *
 * CLK、CS、DIN → 推挽输出（MCU 主控）
 * DO → 浮空输入（从 MISO 读取）
 * IRQ → 上拉输入（未按下时高电平，按下时 XPT2046 拉低）
 */
void Touch_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOE, ENABLE);

    /* CLK + CS + DIN → 推挽输出 */
    GPIO_InitStructure.GPIO_Pin   = T_CLK_PIN | T_CS_PIN | T_DIN_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(T_PORT, &GPIO_InitStructure);

    /* DO → 浮空输入 */
    GPIO_InitStructure.GPIO_Pin  = T_DO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(T_PORT, &GPIO_InitStructure);

    /* IRQ → 上拉输入 */
    GPIO_InitStructure.GPIO_Pin  = T_IRQ_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(T_PORT, &GPIO_InitStructure);

    /* 初始空闲态：CS 高、CLK 高 */
    T_CS_H();
    T_CLK_H();
}

/**
 * @brief  将 ADC 坐标映射为屏幕像素坐标（公共 API）
 *
 * 映射算法（线性插值）：
 *   屏幕 X = (X_MAX - AD_X) × SCREEN_W / (X_MAX - X_MIN)
 *   屏幕 Y = (AD_Y - Y_MIN) × SCREEN_H / (Y_MAX - Y_MIN)
 *
 * 边界保护：超出校准范围的值被钳位到屏幕边缘。
 * X 轴映射时取反（X_MAX - AD_X），适配 XPT2046 的坐标方向。
 *
 * @param  px  输出：屏幕像素 X（0~239）
 * @param  py  输出：屏幕像素 Y（0~319）
 * @return 1 = 有效触摸坐标，0 = 未检测到触摸
 */
uint8_t Touch_Get_Pixel(uint16_t *px, uint16_t *py)
{
    uint16_t ad_x, ad_y;

    if (!Touch_Get_Coordinate(&ad_x, &ad_y)) return 0;   /* 未触摸 */

    /* X 轴映射（取反） */
    if (ad_x <= X_MIN)        *px = SCREEN_W - 1;
    else if (ad_x >= X_MAX)   *px = 0;
    else                      *px = (X_MAX - ad_x) * SCREEN_W / (X_MAX - X_MIN);

    /* Y 轴映射 */
    if (ad_y <= Y_MIN)        *py = 0;
    else if (ad_y >= Y_MAX)   *py = SCREEN_H - 1;
    else                      *py = (ad_y - Y_MIN) * SCREEN_H / (Y_MAX - Y_MIN);

    return 1;
}
