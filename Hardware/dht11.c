/**
 * @file    dht11.c
 * @brief   DHT11 数字温湿度传感器驱动 — 单总线协议实现
 *
 * DHT11 通信流程（MCU 视角）：
 *   1. MCU 输出低电平 ≥18ms（起始信号）
 *   2. MCU 释放总线，上拉电阻拉高 20~40μs
 *   3. DHT11 应答：拉低 80μs → 拉高 80μs
 *   4. DHT11 发送 40 位数据（湿度整数/小数 + 温度整数/小数 + 校验和）
 *   5. 校验：前 4 字节累加 == 第 5 字节则有效
 *
 * 时序关键：每位数据以 50μs 低电平开头，之后高电平时长区分 0（26~28μs）和 1（70μs）
 */

#include "dht11.h"
#include "debug.h"

/**
 * @brief  DHT11 GPIO 初始化
 *
 * 将 PA8 配置为推挽输出、50MHz，初始输出高电平（总线空闲态）。
 */
void DHT11_Init(void)
{
    GPIO_InitTypeDef g;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    g.GPIO_Pin   = DHT11_PIN;
    g.GPIO_Mode  = GPIO_Mode_Out_PP;   /* 推挽输出 */
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_PORT, &g);
    GPIO_SetBits(DHT11_PORT, DHT11_PIN); /* 总线空闲 = 高电平 */
}

/**
 * @brief  将 PA8 切换为输入模式（上拉输入）
 * @note   读取数据前调用，让 MCU 能检测 DHT11 的应答和数据信号
 */
static void DHT11_INPUT(void)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin  = DHT11_PIN;
    g.GPIO_Mode = GPIO_Mode_IPU;       /* 上拉输入，空闲态保持高 */
    GPIO_Init(DHT11_PORT, &g);
}

/**
 * @brief  将 PA8 切换为输出模式（推挽输出）
 * @note   发送起始信号前调用
 */
static void DHT11_OUTPUT(void)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin   = DHT11_PIN;
    g.GPIO_Mode  = GPIO_Mode_Out_PP;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_PORT, &g);
}

/**
 * @brief  读取一个字节（8 位）
 *
 * DHT11 每位数据格式：
 *   - 50μs 低电平起始
 *   - 26~28μs 高 → 逻辑 0
 *   - 70μs 高    → 逻辑 1
 *
 * 读取方法：等待低电平结束 → 延时 40μs（跳过 0 位高电平）→ 读引脚状态
 *   若仍为高电平 → 逻辑 1；已变低 → 逻辑 0
 *
 * @return 读取到的 8 位数据（高位在前，MSB-first）
 */
static uint8_t DHT11_Read_Byte(void)
{
    uint8_t i, dat = 0;
    for (i = 0; i < 8; i++)
    {
        /* 等待 DHT11 拉低完成（每位起始的 50μs 低电平） */
        while (GPIO_ReadInputDataBit(DHT11_PORT, DHT11_PIN) == 0);

        /* 延时 40μs — 若 DHT11 发的是 0，高电平已结束；若是 1，仍在高 */
        Delay_Us(40);

        /* 移位后若引脚仍为高，则该位为 1 */
        dat <<= 1;
        if (GPIO_ReadInputDataBit(DHT11_PORT, DHT11_PIN))
            dat |= 1;

        /* 等待当前位高电平结束（为下一位做准备） */
        while (GPIO_ReadInputDataBit(DHT11_PORT, DHT11_PIN) == 1);
    }
    return dat;
}

/**
 * @brief  读取 DHT11 温度（°C）
 *
 * 完整通信流程：
 *   1. MCU 发起始信号（拉低 20ms 再拉高 30μs）
 *   2. 切换为输入，等待 DHT11 应答
 *   3. 跳过应答低电平和高电平
 *   4. 读取 5 字节数据（湿度整数/小数、温度整数/小数、校验和）
 *   5. 校验通过 → 返回温度整数部分（buf[2]）
 *   6. 任何环节失败 → 返回 0
 *
 * @note  本函数只取温度整数部分（buf[2]），忽略湿度和小数。
 *        失败返回 0 而非 88（原版失败返回 88 会误导 UI）。
 *        读取结束后恢复 PA8 为输出高电平（释放总线）。
 *
 * @return 温度值（0~50°C），失败返回 0
 */
uint8_t DHT11_Read_Temp(void)
{
    uint8_t buf[5]; /* 5 字节数据缓冲区：湿度整/小 + 温度整/小 + 校验 */
    uint8_t i;

    /* ── 步骤 1：MCU 发起始信号 ── */
    DHT11_OUTPUT();
    GPIO_ResetBits(DHT11_PORT, DHT11_PIN);  /* 拉低 ≥18ms */
    Delay_Ms(20);
    GPIO_SetBits(DHT11_PORT, DHT11_PIN);    /* 拉高 20~40μs */
    Delay_Us(30);

    /* ── 步骤 2：切换为输入，等待 DHT11 应答 ── */
    DHT11_INPUT();

    /* 检测 DHT11 应答低电平（~80μs） */
    if (GPIO_ReadInputDataBit(DHT11_PORT, DHT11_PIN) == 0)
    {
        /* 等待应答低电平结束 */
        while (GPIO_ReadInputDataBit(DHT11_PORT, DHT11_PIN) == 0);
        /* 等待应答高电平结束 */
        while (GPIO_ReadInputDataBit(DHT11_PORT, DHT11_PIN) == 1);

        /* ── 步骤 3：读取 5 字节数据 ── */
        for (i = 0; i < 5; i++)
        {
            buf[i] = DHT11_Read_Byte();
        }

        /* ── 步骤 4：校验 — 前 4 字节累加应等于第 5 字节 ── */
        if (buf[0] + buf[1] + buf[2] + buf[3] == buf[4])
        {
            return buf[2]; /* 温度整数部分 */
        }
    }

    /* 失败处理：恢复输出高电平，释放总线 */
    DHT11_OUTPUT();
    GPIO_SetBits(DHT11_PORT, DHT11_PIN);

    return 0; /* 读取失败，返回 0 */
}
