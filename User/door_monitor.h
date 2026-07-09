/**
 * @file    door_monitor.h
 * @brief   门状态监控 — 读取红外传感器并更新 UI
 *
 * 灯光控制由 IR EXTI 中断即时处理，本模块仅负责 UI 刷新。
 */

#ifndef __DOOR_MONITOR_H
#define __DOOR_MONITOR_H

/**
 * @brief  门状态监控处理（主循环调用）
 *
 * 读取 IR_ReadState() 获取稳定门状态，更新 UI 中的门状态色块。
 */
void Door_Process(void);

#endif
