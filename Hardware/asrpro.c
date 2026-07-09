/**
 * @file    asrpro.c
 * @brief   ASRPRO 语音识别模块驱动实现 — UART4 通信
 *
 * 通信协议：9600-N-8-1，中断接收 + 环形缓冲区
 *
 * ASRPRO 上报温度数据使用 BCD 编码：
 *   - 0x00 ~ 0x15 表示 0°C ~ 15°C（十位 << 4 | 个位）
 *   - 0x21 ~ 0x25 表示 -1°C ~ -5°C（低 4 位为绝对值）
 */

#include "asrpro.h"
#include "debug.h"
#include "touch_handler.h"

/* ── 引脚 ── */
#define ASR_TX_PORT GPIOC
#define ASR_TX_PIN  GPIO_Pin_10   /* PC10 → ASRPRO PA3 (RX) */
#define ASR_RX_PORT GPIOC
#define ASR_RX_PIN  GPIO_Pin_11   /* PC11 → ASRPRO PA2 (TX) */

/* ── 中断接收环形缓冲区 ── */
#define ASR_RX_BUF_SIZE   32                      /* 32 字节环形缓冲 */
static uint8_t  asr_rx_buf[ASR_RX_BUF_SIZE];
static volatile uint8_t  asr_rx_head = 0;         /* 写指针（ISR 修改） */
static volatile uint8_t  asr_rx_tail = 0;         /* 读指针（主循环修改） */

/**
 * @brief  ASRPRO 初始化
 *
 * 配置流程：
 *   1. 使能 AFIO 时钟，确保 USART3 未重映射到 PC10/PC11（保护 UART4 独占）
 *   2. PC10 配置为复用推挽输出（UART4_TX）
 *   3. PC11 配置为上拉输入（UART4_RX, 空闲高电平保证稳定）
 *   4. UART4：9600-8-N-1，收发模式
 *   5. NVIC 使能 UART4 接收中断，优先级 3-3
 *
 * @note  AFIO_PCFR1 保护是必要的：CH32V307 的 USART3 可重映射到 PC10/PC11，
 *        与 UART4 冲突。显式禁用该重映射确保 UART4 独占引脚。
 */
void ASRPRO_Init(void)
{
    GPIO_InitTypeDef  g;
    USART_InitTypeDef us;
    NVIC_InitTypeDef  nvic;

    /* 显式确保 USART3 未重映射到 PC10/PC11，保护 UART4 独占 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
    GPIO_PinRemapConfig(GPIO_PartialRemap_USART3, DISABLE);

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_UART4, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);

    /* PC10 = UART4_TX（复用推挽） */
    g.GPIO_Pin   = ASR_TX_PIN;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    g.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_Init(ASR_TX_PORT, &g);

    /* PC11 = UART4_RX（上拉输入，保证空闲态稳定高电平） */
    g.GPIO_Pin  = ASR_RX_PIN;
    g.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(ASR_RX_PORT, &g);

    /* UART4 参数：9600-N-8-1 */
    us.USART_BaudRate            = 9600;
    us.USART_WordLength          = USART_WordLength_8b;
    us.USART_StopBits            = USART_StopBits_1;
    us.USART_Parity              = USART_Parity_No;
    us.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    us.USART_Mode                = USART_Mode_Tx | USART_Mode_Rx;

    USART_Init(ASR_USART, &us);
    USART_Cmd(ASR_USART, ENABLE);

    /* NVIC — UART4 接收中断，优先级 3-3 */
    nvic.NVIC_IRQChannel                   = UART4_IRQn;
    nvic.NVIC_IRQChannelPreemptionPriority = 3;
    nvic.NVIC_IRQChannelSubPriority        = 3;
    nvic.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&nvic);

    USART_ITConfig(ASR_USART, USART_IT_RXNE, ENABLE);

    printf("[ASRPRO] UART4 init OK, AFIO_PCFR1=0x%08lX\r\n", AFIO->PCFR1);
}

/**
 * @brief  UART4 接收中断服务函数
 *
 * 每收到 1 字节，存入环形缓冲区。
 * 同时处理 ORE（溢出）错误标志，防止溢出导致接收锁死。
 *
 * @note  使用 WCH 快速中断约定
 */
void UART4_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));

void UART4_IRQHandler(void)
{
    /* 接收数据就绪 */
    if (USART_GetITStatus(ASR_USART, USART_IT_RXNE) != RESET)
    {
        asr_rx_buf[asr_rx_head] = USART_ReceiveData(ASR_USART);
        asr_rx_head = (asr_rx_head + 1) % ASR_RX_BUF_SIZE;  /* 环形递增 */
    }

    /* 溢出错误 — 读 DR 清除标志，防止锁死 */
    if (USART_GetFlagStatus(ASR_USART, USART_FLAG_ORE) != RESET)
        USART_ReceiveData(ASR_USART);
}

/**
 * @brief  从环形缓冲区读取一个字节
 * @param  byte  输出参数，存放读到的字节
 * @return 1 = 读到数据，0 = 缓冲区空
 */
uint8_t ASRPRO_ReadByte(uint8_t *byte)
{
    if (asr_rx_head == asr_rx_tail) return 0;   /* 缓冲空 */

    *byte = asr_rx_buf[asr_rx_tail];
    asr_rx_tail = (asr_rx_tail + 1) % ASR_RX_BUF_SIZE;
    return 1;
}

/**
 * @brief  阻塞发送字符串到 ASRPRO
 * @param  s  要发送的字符串（'\0' 结尾）
 *
 * 发送完最后一个字节后等待 TC（发送完成）标志，确保数据完全移出移位寄存器。
 */
void ASRPRO_SendStr(const char *s)
{
    while (*s) {
        USART_SendData(ASR_USART, (uint8_t)*s++);
        while (USART_GetFlagStatus(ASR_USART, USART_FLAG_TXE) == RESET); /* 等待发送寄存器空 */
    }
    while (USART_GetFlagStatus(ASR_USART, USART_FLAG_TC) == RESET);     /* 等待发送完成 */
}

/**
 * @brief  ASRPRO 数据处理（主循环周期性调用）
 *
 * 从环形缓冲区逐字节读取并解析 BCD 编码温度值：
 *   - 0x00 ~ 0x15：正温度，十位 = byte >> 4，个位 = byte & 0x0F
 *     → 实际温度 = 十位 × 10 + 个位
 *   - 0x21 ~ 0x25：负温度，绝对值 = byte & 0x0F
 *     → 实际温度 = -绝对值
 *
 * 解析结果通过 Touch_SetTemp() 同步到触摸模块的设定温度。
 */
void ASRPRO_Process(void)
{
    uint8_t b;
    while (ASRPRO_ReadByte(&b))
    {
        if (b <= 0x15)
        {
            /* 正温度 BCD：如 0x15 → 1×10 + 5 = 15°C */
            Touch_SetTemp((int8_t)(((b >> 4) * 10) + (b & 0x0F)));
        }
        else if (b >= 0x21 && b <= 0x25)
        {
            /* 负温度：如 0x23 → -(3) = -3°C */
            Touch_SetTemp(-(int8_t)(b & 0x0F));
        }
    }
}
