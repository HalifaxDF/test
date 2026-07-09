/**
 * @file    alarm.c
 * @brief   报警模块实现 — 门报警与气体报警状态机
 *
 * 门报警（三态状态机）：
 *   DOOR_IDLE      — 门关，无报警
 *   DOOR_COUNTING  — 门开，正在计时
 *   DOOR_TRIGGERED — 超时，已触发语音报警
 *
 * 气体报警（两态状态机）：
 *   GAS_IDLE       — 气体正常
 *   GAS_ALARMING   — 气体异常，正在报警
 */

#include "alarm.h"
#include "asrpro.h"
#include "debug.h"
#include "gas_sensor.h"
#include "ir.h"
#include "timer.h"
#include "touch_handler.h"

/* ═══════════════════════════════════════════
   门报警状态机（开门超过 DOOR_ALARM_SEC 秒触发）
   ═══════════════════════════════════════════ */
typedef enum {
    DOOR_IDLE,       /* 空闲：门关或刚开 */
    DOOR_COUNTING,   /* 计时中：门持续开着 */
    DOOR_TRIGGERED,  /* 已触发：超时已发送语音 */
} DoorState_t;

static DoorState_t s_door_state   = DOOR_IDLE;
static uint8_t     s_door_counter = 0;   /* 已计时秒数 */

/* ═══════════════════════════════════════════
   气体报警状态机（检测到立即触发，清除后复位）
   ═══════════════════════════════════════════ */
typedef enum {
    GAS_IDLE,       /* 空闲 */
    GAS_ALARMING,   /* 报警中 */
} GasAlarmState_t;

static GasAlarmState_t s_gas_state = GAS_IDLE;

/**
 * @brief  报警统一处理（主循环调用）
 *
 * 门报警流程：
 *   IDLE → 检测到开门 → COUNTING
 *   COUNTING → 持续开门 + 累加 alarm_tick_cnt → 达阈值 → TRIGGERED
 *   COUNTING → 门关闭 → 回 IDLE
 *   TRIGGERED → 门关闭 → 回 IDLE
 *
 * 气体报警流程：
 *   IDLE → Gas_GetState() == GAS_STATE_ALARM → ALARMING（发语音）
 *   ALARMING → 气体恢复正常 → IDLE
 */
void Alarm_Process(void)
{
    /* ═══ 门报警 ═══ */
    uint8_t door_open = IR_ReadState();

    switch (s_door_state)
    {
    case DOOR_IDLE:
        /* 空闲状态：清零累加器 */
        alarm_tick_cnt = 0;
        if (door_open) {
            s_door_state   = DOOR_COUNTING;    /* 门开了 → 开始计时 */
            s_door_counter = 0;
            printf("[DOOR] -> COUNTING\r\n");
        }
        break;

    case DOOR_COUNTING:
        /* 门关了 → 取消计时 */
        if (!door_open) {
            s_door_state   = DOOR_IDLE;
            s_door_counter = 0;
            printf("[DOOR] -> IDLE (closed)\r\n");
            break;
        }

        /* 门持续开着 → 累加计时 */
        {
            uint8_t ticks = alarm_tick_cnt;    /* 读取 ISR 累加的秒数 */
            if (ticks) {
                alarm_tick_cnt  = 0;            /* 消费计数器 */
                s_door_counter += ticks;
                if (s_door_counter >= DOOR_ALARM_SEC) {
                    s_door_state   = DOOR_TRIGGERED;
                    s_door_counter = 0;
                    printf("[DOOR] -> TRIGGERED, sending \"door\"\r\n");
                    ASRPRO_SendStr("door");     /* 语音播放 "门未关" */
                }
            }
        }
        break;

    case DOOR_TRIGGERED:
        /* 门关闭后才回到空闲（避免重复报警） */
        if (!door_open) {
            s_door_state = DOOR_IDLE;
            printf("[DOOR] -> IDLE (door closed)\r\n");
        }
        break;
    }

    /* ═══ 气体报警 ═══ */
    uint8_t gas_alarming = (Gas_GetState() == GAS_STATE_ALARM);

    switch (s_gas_state)
    {
    case GAS_IDLE:
        if (gas_alarming) {
            printf("[GAS] -> ALARMING, sending \"gas\"\r\n");
            ASRPRO_SendStr("gas");              /* 语音播放 "气体异常" */
            s_gas_state = GAS_ALARMING;
        }
        break;

    case GAS_ALARMING:
        if (!gas_alarming) {
            s_gas_state = GAS_IDLE;             /* 气体恢复 → 解除报警 */
            printf("[GAS] -> IDLE\r\n");
        }
        break;
    }
}
