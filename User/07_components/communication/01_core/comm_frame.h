#ifndef COMM_FRAME_H
#define COMM_FRAME_H

#include <stdint.h>
#include "comm_protocol.h"

/* ============================ 组帧与 TLV 工具 ============================
 * 纯 C 实现，无平台依赖、无动态内存，头侧与身子侧共用同一份源码。
 * 返回值：0 成功，非 0 失败（与项目 service 层约定一致）。
 * ==================================================================== */

/**
 * @brief 计算 CRC16/CCITT-FALSE（初值 0xFFFF，多项式 0x1021，不反射）。
 * @param data 数据起始地址。
 * @param length 数据长度（字节）。
 * @return 16 位校验值。
 */
uint16_t comm_crc16(const uint8_t *data, uint32_t length);

/**
 * @brief 判断命令字是否属于已注册的白名单。
 * @param type 待检查的命令字。
 * @return 1 合法，0 非法（失步重同步时用于过滤）。
 */
uint8_t comm_type_is_valid(uint8_t type);

/**
 * @brief 把帧描述序列化为完整字节流（含 magic、CRC 小端）。
 * @param frame 帧描述，payload 长度不得超过 COMM_MAX_PAYLOAD。
 * @param out 输出缓冲。
 * @param out_size 输出缓冲容量。
 * @param written 成功时回写实际写入长度，可为 NULL。
 * @return 0 成功，非 0 参数错误或缓冲不足。
 */
int comm_frame_build(const comm_frame_t *frame,
                     uint8_t *out,
                     uint32_t out_size,
                     uint32_t *written);

/**
 * @brief 在 TLV 载荷中查找指定类型的第一个条目。
 * @param payload 载荷起始地址。
 * @param payload_len 载荷长度。
 * @param type TLV 类型。
 * @param value 成功时回写 value 起始地址（指向 payload 内部）。
 * @param value_len 成功时回写 value 长度。
 * @return 0 找到，非 0 未找到或载荷格式非法。
 */
int comm_tlv_find(const uint8_t *payload,
                  uint16_t payload_len,
                  uint8_t type,
                  const uint8_t **value,
                  uint8_t *value_len);

/**
 * @brief 向载荷追加一条 TLV。
 * @param payload 载荷缓冲。
 * @param capacity 载荷缓冲容量。
 * @param used 当前已用长度，成功时累加。
 * @param type TLV 类型。
 * @param value TLV 数据，长度为 0 时可为 NULL。
 * @param value_len TLV 数据长度（不超过 255）。
 * @return 0 成功，非 0 容量不足或参数错误。
 */
int comm_tlv_append(uint8_t *payload,
                    uint16_t capacity,
                    uint16_t *used,
                    uint8_t type,
                    const uint8_t *value,
                    uint8_t value_len);

/**
 * @brief 读取一条 4 字节小端 TLV。
 * @param payload 载荷起始地址。
 * @param payload_len 载荷长度。
 * @param type TLV 类型。
 * @param value 成功时回写数值。
 * @return 0 成功，非 0 未找到或长度不符。
 */
int comm_tlv_get_u32(const uint8_t *payload,
                     uint16_t payload_len,
                     uint8_t type,
                     uint32_t *value);

/**
 * @brief 追加一条 4 字节小端 TLV。
 * @param payload 载荷缓冲。
 * @param capacity 载荷缓冲容量。
 * @param used 当前已用长度，成功时累加。
 * @param type TLV 类型。
 * @param value 待写入数值。
 * @return 0 成功，非 0 容量不足或参数错误。
 */
int comm_tlv_append_u32(uint8_t *payload,
                        uint16_t capacity,
                        uint16_t *used,
                        uint8_t type,
                        uint32_t value);

/**
 * @brief 追加一条 2 字节小端 TLV。
 * @param payload 载荷缓冲。
 * @param capacity 载荷缓冲容量。
 * @param used 当前已用长度，成功时累加。
 * @param type TLV 类型。
 * @param value 待写入数值。
 * @return 0 成功，非 0 容量不足或参数错误。
 */
int comm_tlv_append_u16(uint8_t *payload,
                        uint16_t capacity,
                        uint16_t *used,
                        uint8_t type,
                        uint16_t value);

/**
 * @brief 读取一条 2 字节小端 TLV。
 * @param payload 载荷起始地址。
 * @param payload_len 载荷长度。
 * @param type TLV 类型。
 * @param value 成功时回写数值。
 * @return 0 成功，非 0 未找到或长度不符。
 */
int comm_tlv_get_u16(const uint8_t *payload,
                     uint16_t payload_len,
                     uint8_t type,
                     uint16_t *value);

#endif /* COMM_FRAME_H */
