#ifndef COMM_PROTOCOL_H
#define COMM_PROTOCOL_H

#include <stdint.h>

/* ========================= 头身统一通信契约 =========================
 *
 * 本文件是头侧（ESP32 / FreeRTOS）与身子侧（STM32 / 裸机）共用的
 * 唯一契约头文件。只描述线上的字节，不包含任何平台相关定义：
 * 不 include HAL、board.h、FreeRTOS.h，不做动态内存分配。
 *
 * 帧布局（帧头定长 + 载荷变长 + 帧尾定长校验）：
 *   magic 2B | version 1B | type 1B | seq 1B | length 2B
 *   | payload 0..64B | crc16 2B
 *
 * 顺序理由：version 最早用于拒绝不兼容版本；ver/type/seq 组成语义块；
 * length 作为边界字段紧贴载荷，是解析状态机的转换点。
 * CRC16 覆盖 version..payload，magic 不覆盖（专用于逐字节重同步）。
 * ================================================================== */

/* 协议主版本：不匹配直接拒绝，不做兼容猜测。 */
#define COMM_PROTOCOL_VERSION            1U

#define COMM_FRAME_MAGIC_0               0x5AU
#define COMM_FRAME_MAGIC_1               0xA5U

/* magic2 + version1 + type1 + seq1 + length2 = 7B */
#define COMM_HEADER_SIZE                 7U
#define COMM_CRC_SIZE                    2U

/* 载荷上限：115200 8N1 下整帧 73B 约 6.3ms，小于 10ms 显示周期，
 * 且 service_uart 的 256B 环形缓冲可容纳 3 帧以上。 */
#define COMM_MAX_PAYLOAD                 64U
#define COMM_MAX_FRAME_SIZE              (COMM_HEADER_SIZE + COMM_MAX_PAYLOAD + COMM_CRC_SIZE)

/* 半帧超时：收到一部分后超过该时间未收齐，重置状态机。 */
#define COMM_FRAME_TIMEOUT_MS            50U

/* 帧内字节偏移（length 为小端）。 */
#define COMM_OFF_MAGIC_0                 0U
#define COMM_OFF_MAGIC_1                 1U
#define COMM_OFF_VERSION                 2U
#define COMM_OFF_TYPE                    3U
#define COMM_OFF_SEQ                     4U
#define COMM_OFF_LENGTH_L                5U
#define COMM_OFF_LENGTH_H                6U
#define COMM_OFF_PAYLOAD                 COMM_HEADER_SIZE

/* ============================ 命令字 ============================
 * 稳定 ID 空间：新增头/身子只加 ID，不改帧结构。
 * 枚举值不连续，必须用 comm_type_is_valid() 做白名单校验。
 * ================================================================ */
typedef enum
{
    COMM_TYPE_HANDSHAKE      = 0x01U,
    COMM_TYPE_CAPABILITY     = 0x02U,
    COMM_TYPE_COMMAND        = 0x03U,
    COMM_TYPE_STATUS         = 0x04U,
    COMM_TYPE_HEARTBEAT      = 0x05U,
    COMM_TYPE_ACK            = 0x06U,

    COMM_TYPE_OTA_BEGIN      = 0x10U,
    COMM_TYPE_OTA_DATA       = 0x11U,
    COMM_TYPE_OTA_END        = 0x12U,
    COMM_TYPE_OTA_ABORT      = 0x13U
} comm_type_t;

/* ============================ TLV 类型 ============================
 * 载荷一律用 TLV（type 1B + len 1B + value N）组织，避免每种
 * 命令定义一套结构体，能力位图与动作/表情 ID 集合可自由增删。
 * ================================================================ */
typedef enum
{
    COMM_TLV_CAPABILITY      = 0x01U, /* 4B 小端 uint32 */
    COMM_TLV_DEVICE_ID       = 0x02U, /* 变长字符串 */
    COMM_TLV_TARGET          = 0x03U, /* 1B：见 COMM_TARGET_* */
    COMM_TLV_ACTION_ID       = 0x04U, /* 2B 小端 uint16 */
    COMM_TLV_EMOTION_ID      = 0x05U, /* 2B 小端 uint16 */
    COMM_TLV_STATUS_CODE     = 0x06U, /* 1B：见 comm_status_t */
    COMM_TLV_ACK_SEQ         = 0x07U, /* 1B：被确认的 seq */

    COMM_TLV_OTA_IMAGE_SIZE  = 0x10U, /* 4B 小端 uint32 */
    COMM_TLV_OTA_IMAGE_CRC   = 0x11U, /* 4B 小端 uint32（CRC32） */
    COMM_TLV_OTA_CHUNK_SEQ   = 0x12U, /* 2B 小端 uint16 */
    COMM_TLV_OTA_CHUNK_DATA  = 0x13U  /* 变长字节流 */
} comm_tlv_type_t;

/* 能力位图：握手时交换，头按身子的能力决定发什么命令。 */
#define COMM_CAP_MOTOR                   (1UL << 0)
#define COMM_CAP_ENCODER                 (1UL << 1)
#define COMM_CAP_LIMIT_SWITCH            (1UL << 2)
#define COMM_CAP_IMU                     (1UL << 3)
#define COMM_CAP_DISPLAY                 (1UL << 4)
#define COMM_CAP_OTA                     (1UL << 5)

/* 升级目标：头侧收到身子固件时可用于转发判定。 */
#define COMM_TARGET_HEAD                 0U
#define COMM_TARGET_BODY                 1U

typedef enum
{
    COMM_STATUS_OK           = 0U,
    COMM_STATUS_UNSUPPORTED  = 1U,
    COMM_STATUS_BUSY         = 2U,
    COMM_STATUS_CRC_ERROR    = 3U,
    COMM_STATUS_SEQ_ERROR    = 4U,
    COMM_STATUS_REJECTED     = 5U
} comm_status_t;

/**
 * @brief 已解析或待发送的帧描述。
 *
 * payload 在解析结果中指向解析器内部静态缓冲，仅在下一次
 * comm_parser_feed() 之前有效；组帧时指向调用方缓冲。
 */
typedef struct
{
    uint8_t        version;
    uint8_t        type;
    uint8_t        seq;
    uint16_t       length;
    const uint8_t *payload;
} comm_frame_t;

#endif /* COMM_PROTOCOL_H */
