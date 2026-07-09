/**
 * @file    config.h
 * @brief   项目全局配置 — WiFi/MQTT 凭证 + 系统参数集中管理
 *
 * 所有敏感凭证（WiFi 密码、MQTT Token）和可调系统参数集中于此文件，
 * 通过宏定义供各模块引用，便于部署时统一修改。
 */

#ifndef __CONFIG_H
#define __CONFIG_H

/* ═══════════════════════════════════════════
   项目配置 — WiFi / OneNET / 阈值等
   所有敏感凭证和可调参数集中于此
   ═══════════════════════════════════════════ */

/* ── WiFi 凭据 ── */
#define WIFI_SSID       "vivo Y78m"     /* WiFi 热点名称 */
#define WIFI_PASSWORD   "411797531"     /* WiFi 密码 */

/* ── OneNET MQTT 凭据 ──
 * OneNET 多协议接入平台，使用 MQTT 协议。
 * 设备名称（MQTT_DEVICE）和产品 ID（MQTT_PRODUCT）在 OneNET 控制台创建。
 * MQTT_TOKEN 由 OneNET 平台生成，包含签名认证信息。
 */
#define MQTT_DEVICE     "mytext"
#define MQTT_PRODUCT    "42jmo8PZI1"
#define MQTT_TOKEN      "version=2018-10-31&res=products%2F42jmo8PZI1%2Fdevices%2Fmytext&et=1805693871&method=md5&sign=Op8xi%2BZUCUqP6yGIhyKiBw%3D%3D"
#define MQTT_BROKER     "mqtts.heclouds.com"       /* OneNET MQTT 服务器地址 */
#define MQTT_PORT       1883                        /* MQTT 端口（非加密） */

/* ── MQTT 主题 ──
 * PUB_TOPIC: 设备 → 云平台（上报属性）
 * SUB_TOPIC: 云平台 → 设备（下发指令）
 */
#define MQTT_PUB_TOPIC  "$sys/" MQTT_PRODUCT "/" MQTT_DEVICE "/thing/property/post"
#define MQTT_SUB_TOPIC  "$sys/" MQTT_PRODUCT "/" MQTT_DEVICE "/thing/property/set"

/* ── 系统参数 ── */
#define DOOR_ALARM_SEC  10       /* 开门报警超时（秒），超过此值触发语音提示       */
#define TEC_HYST        3        /* 制冷滞回温差（°C），防止继电器频繁动作        */
#define TEMP_MIN        10       /* DHT11 温度有效范围下限（°C）                   */
#define TEMP_MAX        50       /* DHT11 温度有效范围上限（°C）                   */
#define SET_TEMP_MIN    -5       /* 用户可设定温度下限（°C）                       */
#define SET_TEMP_MAX    15       /* 用户可设定温度上限（°C）                       */

/* ── WiFi 上报间隔（秒） ── */
#define WIFI_REPORT_INTERVAL  3  /* 定时上报温度、门状态、气体状态到云平台 */

/* ── 气体传感器 ── */
#define GAS_WARMUP_SEC  5        /* MQ-5 预热时间（秒），期间不报警               */

/* ── 红外门传感器去抖次数 ── */
#define IR_DEBOUNCE     8        /* 需连续 N 次读到相同值才更新稳定门状态         */

#endif
