#include "esp01s.h"
#include "debug.h"
#include "config.h"
#include <stdio.h>
#include <string.h>
#include "door_monitor.h"
#include "touch_handler.h"
#include "gas_sensor.h"

/* ════════════════════════════════════════════════════════════════
   ESP-01S 驱动 — USART3 硬件串口, MQTT + OneNET 云
   PB10→底板RXD, PB11→底板TXD
   凭证等配置见 User/config.h
   ════════════════════════════════════════════════════════════════ */

/* ── 接收缓冲区 ── */
#define ESP_RX_BUF_SIZE    512
static uint8_t  esp_rx_buf[ESP_RX_BUF_SIZE];
static volatile uint16_t esp_rx_head = 0;

/* ── 连接状态 ── */
static volatile uint8_t  esp_client_connected = 0;

/* ── 前向声明 ── */
static uint8_t  ESP_SendCmd(const char *cmd, const char *expect, uint32_t timeout_ms);
static void     ESP_ClearRx(void);

/* ════════════════════════════════════════════════════════════════
   硬件初始化
   ════════════════════════════════════════════════════════════════ */
void ESP01S_GPIO_Init(void)
{
    GPIO_InitTypeDef  g;
    USART_InitTypeDef us;
    NVIC_InitTypeDef  nvic;

    /* 时钟 */
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    /* PB11 = USART3_RX (上拉输入) — 先配 RX 以免受 TX 干扰 */
    g.GPIO_Pin  = GPIO_Pin_11;
    g.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOB, &g);

    /* PB10 先输出高电平保持 200ms，防止上电噪声干扰 ESP 启动 */
    g.GPIO_Pin   = GPIO_Pin_10;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    g.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOB, &g);
    GPIO_SetBits(GPIOB, GPIO_Pin_10);
    Delay_Ms(200);

    /* 然后切为 USART3_TX (复用推挽) */
    g.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOB, &g);

    us.USART_BaudRate            = 115200;
    us.USART_WordLength          = USART_WordLength_8b;
    us.USART_StopBits            = USART_StopBits_1;
    us.USART_Parity              = USART_Parity_No;
    us.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    us.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;

    USART_Init(ESP_USART, &us);
    USART_Cmd(ESP_USART, ENABLE);

    /* NVIC — 接收中断 */
    nvic.NVIC_IRQChannel                   = USART3_IRQn;
    nvic.NVIC_IRQChannelPreemptionPriority = 2;
    nvic.NVIC_IRQChannelSubPriority        = 2;
    nvic.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&nvic);
}

/* ════════════════════════════════════════════════════════════════
   USART3 中断 — 每收到 1 字节存入环形缓冲
   ════════════════════════════════════════════════════════════════ */
void USART3_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));

void USART3_IRQHandler(void)
{
    if(USART_GetITStatus(ESP_USART, USART_IT_RXNE) != RESET)
    {
        uint8_t ch = USART_ReceiveData(ESP_USART);
        /* 存入缓冲区（简单 FIFO，不检查溢出，已经够大） */
        esp_rx_buf[esp_rx_head] = ch;
        if(esp_rx_head < ESP_RX_BUF_SIZE - 1)
            esp_rx_head++;
    }
}

/* ════════════════════════════════════════════════════════════════
   基础收发
   ════════════════════════════════════════════════════════════════ */

/* 清空接收缓冲 */
static void ESP_ClearRx(void)
{
    esp_rx_head = 0;
}

/* 发送字符串 */
static void ESP_SendStr(const char *s)
{
    while(*s)
    {
        USART_SendData(ESP_USART, *s++);
        while(USART_GetFlagStatus(ESP_USART, USART_FLAG_TXE) == RESET);
    }
    /* 等待最后一个字节完全移出 */
    while(USART_GetFlagStatus(ESP_USART, USART_FLAG_TC) == RESET);
}

/* 定义 ESP_LOG 为 0 时屏蔽 AT 指令收发日志, 为 1 时恢复 */
#define ESP_LOG  0

/* 发送 AT 指令，等待期望响应。成功返回 1，超时返回 0 */
static uint8_t ESP_SendCmd(const char *cmd, const char *expect, uint32_t timeout_ms)
{
#if ESP_LOG
    printf("[ESP] >> %s\r\n", cmd);
#endif

    ESP_ClearRx();
    ESP_SendStr(cmd);
    ESP_SendStr("\r\n");

    while(1)
    {
        if(esp_rx_head > 0)
        {
            esp_rx_buf[esp_rx_head] = '\0';
            if(strstr((const char *)esp_rx_buf, expect))
            {
#if ESP_LOG
                printf("[ESP] << %s\r\n", esp_rx_buf);
#endif
                return 1;
            }
        }

        if(timeout_ms == 0) break;

        /* 拆成 5 个 10ms 片，每片间隙刷新 UI（门 + 触摸 + 气敏） */
        for(uint8_t t = 0; t < 5; t++)
        {
            Delay_Ms(10);
            Door_Process();
            Touch_Process();
            Gas_Process();
        }
        timeout_ms = (timeout_ms > 50) ? (timeout_ms - 50) : 0;
    }

#if ESP_LOG
    if(esp_rx_head > 0)
    {
        esp_rx_buf[esp_rx_head] = '\0';
        printf("[ESP] TIMEOUT: expect=\"%s\", got %d bytes: \"%s\"\r\n",
               expect, esp_rx_head, esp_rx_buf);
    }
    else
    {
        printf("[ESP] TIMEOUT: expect=\"%s\", NO DATA received (head=%d)\r\n",
               expect, esp_rx_head);
    }
#endif
    return 0;
}

/* ════════════════════════════════════════════════════════════════
   MQTT 上电初始化：连 WiFi → MQTT Broker → 订阅指令
   ════════════════════════════════════════════════════════════════ */
void ESP01S_Init(void)
{
    /* 冷启时 ESP 的 boot 日志（74880 波特率）进入已配为 115200 的 USART3，
       会产生帧错误导致接收器锁死。先复位 USART3 并清空错误标志。 */
    USART_Cmd(ESP_USART, DISABLE);
    Delay_Ms(5);
    USART_Cmd(ESP_USART, ENABLE);
    (void)USART_GetFlagStatus(ESP_USART, USART_FLAG_RXNE);
    (void)USART_ReceiveData(ESP_USART);
    ESP_ClearRx();

    /* 开启接收中断 */
    USART_ITConfig(ESP_USART, USART_IT_RXNE, ENABLE);

    Delay_Ms(1000);

    /* ── 1. 重置 ── */
    printf("[ESP] RST...\r\n");
    if(!ESP_SendCmd("AT+RST", "OK", 3000))
    {
        printf("[ESP] ERR: RST no OK\r\n");
        return;
    }
    printf("[ESP] RST OK, waiting reboot...\r\n");
    ESP_ClearRx();
    Delay_Ms(3000);

    /* 再验证一次 AT */
    if(!ESP_SendCmd("AT", "OK", 2000))
    {
        printf("[ESP] ERR: RST verify fail\r\n");
        return;
    }
    printf("[ESP] AT OK\r\n");
    Delay_Ms(500);

    /* ── 2. Station 模式 ── */
    printf("[ESP] Set STA mode...\r\n");
    if(!ESP_SendCmd("AT+CWMODE=1", "OK", 1000))
    {
        printf("[ESP] ERR: CWMODE fail\r\n");
        return;
    }
    printf("[ESP] CWMODE OK\r\n");

    /* ── 3. 连接 WiFi ── */
    printf("[ESP] Join WiFi...\r\n");
    if(!ESP_SendCmd("AT+CWJAP=\"" WIFI_SSID "\",\"" WIFI_PASSWORD "\"", "OK", 15000))
    {
        printf("[ESP] ERR: CWJAP timeout\r\n");
        return;
    }
    printf("[ESP] WiFi connected!\r\n");
    Delay_Ms(1000);

    /* ── 4. MQTT 用户配置 ── */
    printf("[ESP] MQTT user cfg...\r\n");
    {
        static char cfg_cmd[512];
        sprintf(cfg_cmd,
            "AT+MQTTUSERCFG=0,1,\"%s\",\"%s\",\"%s\",0,0,\"\"",
            MQTT_DEVICE, MQTT_PRODUCT, MQTT_TOKEN);
        if(!ESP_SendCmd(cfg_cmd, "OK", 3000))
        {
            printf("[ESP] ERR: MQTTUSERCFG fail\r\n");
            return;
        }
    }
    printf("[ESP] MQTTUSERCFG OK\r\n");

    /* ── 5. 连接 MQTT Broker ── */
    printf("[ESP] MQTT connect...\r\n");
    {
        static char conn_cmd[64];
        sprintf(conn_cmd,
            "AT+MQTTCONN=0,\"%s\",%d,1",
            MQTT_BROKER, MQTT_PORT);
        esp_client_connected = 0;
        if(!ESP_SendCmd(conn_cmd, "OK", 10000))
        {
            printf("[ESP] ERR: MQTTCONN fail\r\n");
            return;
        }
    }
    esp_client_connected = 1;
    printf("[ESP] MQTT connected!\r\n");

    /* ── 6. 订阅指令主题 ── */
    printf("[ESP] Subscribe...\r\n");
    {
        static char sub_cmd[128];
        sprintf(sub_cmd,
            "AT+MQTTSUB=0,\"%s\",1",
            MQTT_SUB_TOPIC);
        if(!ESP_SendCmd(sub_cmd, "OK", 3000))
        {
            printf("[ESP] ERR: MQTTSUB fail\r\n");
            return;
        }
    }
    printf("[ESP] Subscribed OK! Ready.\r\n");
}

/* ════════════════════════════════════════════════════════════════
   连接状态 & 收发
   ════════════════════════════════════════════════════════════════ */

/* 手机是否连上（由应用层根据数据判断） */
uint8_t ESP01S_IsConnected(void)
{
    return esp_client_connected;
}

/* 通过 MQTT 发布数据到 OneNET 云 */
void ESP01S_Send(const char *data, uint16_t len)
{
    if(!esp_client_connected) return;

    /* 构建 AT+MQTTPUB 指令：需要转义 JSON 中的引号 */
    static char pub_cmd[384];
    int pos = sprintf(pub_cmd, "AT+MQTTPUB=0,\"%s\",\"", MQTT_PUB_TOPIC);

    for(uint16_t i = 0; i < len; i++)
    {
        if(data[i] == '"' || data[i] == '\\' || data[i] == ',')
            pub_cmd[pos++] = '\\';  /* 转义 */
        pub_cmd[pos++] = data[i];
    }
    pos += sprintf(pub_cmd + pos, "\",0,0");

    ESP_SendCmd(pub_cmd, "OK", 200);
}

/* 读取 MQTT 下发的数据。返回值: >0=数据长度, 0=无数据, -1=断开 */
int ESP01S_Read(uint8_t *buf, uint16_t max_len)
{
    if(esp_rx_head == 0) return 0;

    /* 检测 "+MQTTDISCONNECTED" — MQTT 断开了 */
    {
        esp_rx_buf[esp_rx_head] = '\0';
        if(strstr((const char *)esp_rx_buf, "+MQTTDISCONNECTED"))
        {
            esp_client_connected = 0;
            printf("[ESP] MQTT disconnected!\r\n");
            ESP_ClearRx();
            return -1;
        }
    }

    /* 检测 "+MQTTSUBRECV:" — 收到指令
       格式: +MQTTSUBRECV:0,"topic",len,payload
       简单处理：跳过 "topic" 部分，取逗号后的内容 */
    {
        esp_rx_buf[esp_rx_head] = '\0';
        char *p = strstr((const char *)esp_rx_buf, "+MQTTSUBRECV:0,");
        if(p)
        {
            /* 跳到第 3 个逗号后面（跳过 topic 字段） */
            p += 16;  /* 跳过 "+MQTTSUBRECV:0," */
            /* 跳过第 1 个引号字段 (topic) */
            char *comma1 = strchr(p, ',');
            if(!comma1) { ESP_ClearRx(); return 0; }
            char *comma2 = strchr(comma1 + 1, ',');
            if(!comma2) { ESP_ClearRx(); return 0; }
            /* comma2+1 就是 payload 开始 */
            char *payload = comma2 + 1;
            uint16_t data_len = esp_rx_head - (uint16_t)(payload - (char *)esp_rx_buf);
            if(data_len > max_len) data_len = max_len;
            memcpy(buf, payload, data_len);
            ESP_ClearRx();
            return data_len;
        }
    }

    /* 没有有用的数据，保留缓冲内容供下次检测 */
    return 0;
}
