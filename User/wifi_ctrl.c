/**
 * @file    wifi_ctrl.c
 * @brief   WiFi 应用层实现 — OneNET MQTT 通信
 *
 * 上报数据（JSON 格式，符合 OneNET 物模型规范）：
 *   {
 *     "id": "<消息ID>",
 *     "params": {
 *       "wdsz": {"value": <设定温度>},
 *       "dqwd": {"value": <当前温度>},
 *       "FridgeDoorStatus": {"value": true/false},
 *       "gas": {"value": true/false}
 *     }
 *   }
 *
 * 下发指令（JSON 格式）：
 *   {"wdsz": <设定温度>, "light": <门灯开关>}
 */

#include "wifi_ctrl.h"
#include "esp01s.h"
#include "timer.h"
#include "touch_handler.h"
#include "temperature.h"
#include "ir.h"
#include "fridge_ctrl.h"
#include "gpio.h"
#include "gas_sensor.h"
#include "config.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* ════════════════════════════════════════════════════════════════
   WiFi 状态机
   ════════════════════════════════════════════════════════════════ */
typedef enum {
    WIFI_INIT,          /* 正在初始化 WiFi + MQTT                     */
    WIFI_CONNECTED,     /* MQTT 已连接，正常通信                      */
} WifiState_t;

static WifiState_t s_state = WIFI_INIT;

/* ── 私有状态 ── */
static uint8_t s_msg_id    = 0;    /* 消息 ID（OneNET 要求唯一，递增） */
static uint8_t s_tx_tick   = 0;    /* 上报间隔秒累加器                 */

/**
 * @brief  从 token 中提取 '=' 后面的整数值，并限制在 [min, max] 内
 *
 * 用于解析 JSON 中的 key:value 对（如 wdsz:5, light:1）。
 * 解析失败或超出范围时返回 min-1（由调用者判断）。
 *
 * @param  token  形如 "key=value" 的字符串
 * @param  min    最小值
 * @param  max    最大值
 * @return 解析到的整数值，失败返回 min-1
 */
static int ExtractInt(const char *token, int min, int max)
{
    const char *eq = strchr(token, '=');     /* 找 '=' */
    if (!eq) return min - 1;                 /* 无等号 → 失败 */

    long v = atol(eq + 1);                   /* atol 比 atoi 稍安全 */
    if (v < min || v > max) return min - 1;  /* 超出范围 → 失败 */
    return (int)v;
}

/**
 * @brief  解析云平台下发的 JSON 指令
 *
 * 支持两种指令：
 *   - wdsz 字段：修改设定温度（范围 SET_TEMP_MIN ~ SET_TEMP_MAX）
 *   - light 字段：控制外接门灯（0 = 关，1 = 开）
 *
 * 解析策略：
 *   1. 复制数据到可修改缓冲区
 *   2. 用 strtok 按逗号拆分
 *   3. 每个 token 去掉首尾空白和引号
 *   4. 匹配 key 前缀（wdsz / light）
 *   5. 提取 value 并验证范围
 *   6. 仅在有效范围内生效
 *
 * @param  data  原始 JSON 数据
 * @param  len   数据长度
 */
static void ParseCommand(const uint8_t *data, int len)
{
    if (len < 1) return;

    /* 复制到可修改缓冲区（strtok 会修改原串） */
    char buf[128];
    if (len >= (int)sizeof(buf)) len = sizeof(buf) - 1;
    memcpy(buf, data, len);
    buf[len] = '\0';

    int wdsz  = 0x7FFF;   /* 哨兵值：0x7FFF 表示未被设置 */
    int light = 0x7FFF;

    /* 按逗号拆分 token */
    char *tok = strtok(buf, ",");
    while (tok)
    {
        /* 去掉首尾空白、花括号、引号 */
        while (*tok == ' ' || *tok == '{' || *tok == '"') tok++;
        char *end = tok + strlen(tok) - 1;
        while (end > tok && (*end == ' ' || *end == '}' || *end == '"'))
            *end-- = '\0';

        /* 匹配 key */
        if (strncmp(tok, "wdsz", 4) == 0) {
            wdsz = ExtractInt(tok, SET_TEMP_MIN, SET_TEMP_MAX);
        } else if (strncmp(tok, "light", 5) == 0) {
            light = ExtractInt(tok, 0, 1);
        }
        tok = strtok(NULL, ",");
    }

    /* 仅在有效范围内生效 */
    if (wdsz != 0x7FFF)
    {
        printf("[WiFi] CMD wdsz=%d\r\n", wdsz);
        Touch_SetTemp((int8_t)wdsz);
    }
    if (light != 0x7FFF)
    {
        printf("[WiFi] CMD light=%d\r\n", light);
        ExtLight_Set((uint8_t)light);
    }
}

/**
 * @brief  WiFi 应用层主循环
 *
 * WIFI_INIT：
 *   调用 ESP01S_Init() 完成 AT 指令连接流程，
 *   成功后切换为 WIFI_CONNECTED。
 *
 * WIFI_CONNECTED：
 *   1. 查看是否有云平台下发的指令（ESP01S_Read）
 *      - rx_len > 0 → 打印调试日志 → ParseCommand 解析
 *      - rx_len < 0 → MQTT 断开 → 回到 WIFI_INIT
 *   2. 每 WIFI_REPORT_INTERVAL 秒上报一次设备属性到 OneNET
 */
void WiFi_Process(void)
{
    uint8_t rx_buf[64];
    int     rx_len;

    switch (s_state)
    {
    /* ── 初始化 ── */
    case WIFI_INIT:
        ESP01S_Init();   /* 执行完整连接流程（WiFi + MQTT） */
        if (ESP01S_IsConnected())
            s_state = WIFI_CONNECTED;    /* 连接成功 */
        break;

    /* ── MQTT 已连接，正常收发 ── */
    case WIFI_CONNECTED:
        /* ① 接收云平台下发的指令 */
        rx_len = ESP01S_Read(rx_buf, sizeof(rx_buf));
        if (rx_len > 0)
        {
            printf("[WiFi] CMD %d bytes: %.*s\r\n", rx_len, rx_len, rx_buf);
            ParseCommand(rx_buf, rx_len);
        }
        else if (rx_len < 0)
        {
            /* MQTT 断开 → 重新初始化 */
            printf("[WiFi] MQTT lost, re-init...\r\n");
            s_state = WIFI_INIT;
            break;
        }

        /* ② 每 WIFI_REPORT_INTERVAL 秒上报一次设备数据 */
        if (tick_wifi_raised)            /* 仅读标志 */
        {
            s_tx_tick++;

            if (s_tx_tick < WIFI_REPORT_INTERVAL) break;  /* 未到间隔 */
            s_tx_tick = 0;

            /* 采集各传感器数据 */
            int8_t  set_t     = Touch_GetSetTemp();
            uint8_t temp      = Temperature_GetValue();
            uint8_t door_open = IR_ReadState();
            uint8_t gas_state = Gas_GetState();

            /* 构造 OneNET 物模型 JSON */
            char json[256];
            int n = sprintf(json,
                "{\"id\":\"%d\",\"params\":{"
                "\"wdsz\":{\"value\":%d},"
                "\"dqwd\":{\"value\":%d},"
                "\"FridgeDoorStatus\":{\"value\":%s},"
                "\"gas\":{\"value\":%s}"
                "}}",
                s_msg_id++,                              /* 消息 ID                */
                set_t,                                   /* 设定温度                */
                temp,                                    /* 当前温度                */
                door_open ? "true" : "false",            /* 门状态（布尔）          */
                (gas_state == GAS_STATE_ALARM) ? "true" : "false");  /* 气体报警 */
            if (n > 0 && n < (int)sizeof(json))
                ESP01S_Send(json, (uint16_t)n);          /* 通过 MQTT 发布 */
        }
        break;
    }
}
