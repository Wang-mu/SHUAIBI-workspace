#ifndef COMM_PARSER_H
#define COMM_PARSER_H

#include <stdint.h>
#include "comm_protocol.h"

/* ====================== 逐字节解析状态机 ======================
 * UART 是字节流，没有硬件帧边界，因此定长帧头也需要 magic 重同步。
 * 状态：WAIT_MAGIC0 -> WAIT_MAGIC1 -> WAIT_HEADER -> WAIT_PAYLOAD
 * 帧头 7B 一次读齐后统一校验 version / type 白名单 / length 上限，
 * 再按 length 收余下字节（含 2B CRC），最后做 CRC16 校验。
 * 长度越界、版本不符、超时、CRC 失败一律回到 WAIT_MAGIC0。
 * =========================================================== */

typedef enum
{
    COMM_PARSER_WAIT_MAGIC0 = 0,
    COMM_PARSER_WAIT_MAGIC1,
    COMM_PARSER_WAIT_HEADER,
    COMM_PARSER_WAIT_PAYLOAD
} comm_parser_state_t;

typedef struct
{
    comm_parser_state_t state;
    uint8_t  frame[COMM_MAX_FRAME_SIZE];
    uint16_t index;          /* 已收字节数（从 magic0 起） */
    uint16_t expected;       /* 完整帧长度 */
    uint32_t last_byte_ms;   /* 最近一个字节到达时间 */
    uint32_t dropped_frames; /* 丢弃帧计数（校验失败/超时/越界） */
    uint32_t accepted_frames;
} comm_parser_t;

/**
 * @brief 初始化解析器。
 * @param self 解析器实例。
 * @param now_ms 当前毫秒时间。
 */
void comm_parser_init(comm_parser_t *self, uint32_t now_ms);

/**
 * @brief 重置到重同步起始态，不清除统计计数。
 * @param self 解析器实例。
 */
void comm_parser_reset(comm_parser_t *self);

/**
 * @brief 喂入一个字节。
 * @param self 解析器实例。
 * @param byte 收到的字节。
 * @param now_ms 当前毫秒时间，用于帧超时判定。
 * @param out 收到完整且校验通过的帧时回写帧描述。
 * @return 1 收到完整帧；0 继续接收；-1 本帧被丢弃（已自动复位）。
 * @note 返回 1 时 out->payload 指向解析器内部缓冲，仅在下一次
 *       comm_parser_feed() 或 comm_parser_reset() 之前有效。
 */
int comm_parser_feed(comm_parser_t *self,
                     uint8_t byte,
                     uint32_t now_ms,
                     comm_frame_t *out);

/**
 * @brief 检查半帧超时，超时则复位状态机。
 * @param self 解析器实例。
 * @param now_ms 当前毫秒时间。
 * @return 1 发生了超时复位，0 未超时。
 */
int comm_parser_check_timeout(comm_parser_t *self, uint32_t now_ms);

/** @brief 读取丢弃帧计数。 @param self 解析器实例。 @return 计数值。 */
uint32_t comm_parser_dropped(const comm_parser_t *self);

/** @brief 读取接收帧计数。 @param self 解析器实例。 @return 计数值。 */
uint32_t comm_parser_accepted(const comm_parser_t *self);

#endif /* COMM_PARSER_H */
