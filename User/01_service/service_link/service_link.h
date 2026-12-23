#ifndef SERVICE_LINK_H
#define SERVICE_LINK_H

#include <stdint.h>
#include "comm_protocol.h"

/* ============================ 头身链路服务 ============================
 *
 * 位置：01_service/，属于"跨驱动的业务流程"。
 * 负责：组装 comm_port 回调、消费 service_uart 的字节流、握手与能力
 *       交换、心跳与失联处理、把命令按类型分发给各业务服务。
 * 不负责：组帧/CRC/解析（07_components/communication/01_core）。
 * 返回值：0 成功，非 0 失败。
 * ================================================================== */

typedef enum
{
    SERVICE_LINK_DOWN = 0,   /* 未完成握手 */
    SERVICE_LINK_HANDSHAKING,
    SERVICE_LINK_READY,
    SERVICE_LINK_LOST        /* 心跳超时，业务应进入安全态 */
} service_link_state_t;

/**
 * @brief 命令处理器，返回 0 表示已处理，非 0 会回 ACK 带错误状态。
 * @param frame 已校验的完整帧。
 * @param context 注册时传入的上下文。
 * @return 0 成功，非 0 失败（映射为 comm_status_t）。
 */
typedef int (*service_link_handler_t)(const comm_frame_t *frame, void *context);

/** @brief 失联回调，用于停电机、切换失联表情等安全动作。 */
typedef void (*service_link_lost_handler_t)(void *context);

/**
 * @brief 初始化链路服务，绑定串口/时基回调并启动握手。
 * @return 0 成功，非 0 失败。
 */
int service_link_init(void);

/**
 * @brief 周期处理：收字节、解析、心跳、超时、分发。
 * @param now_ms 当前毫秒时间，由通信任务传入。
 */
void service_link_process(uint32_t now_ms);

/**
 * @brief 发送一帧（内部完成组帧与 CRC）。
 * @param type 命令字。
 * @param seq 序号，用于 ACK 去重/重传。
 * @param payload TLV 载荷，长度为 0 时可为 NULL。
 * @param length 载荷长度，不得超过 COMM_MAX_PAYLOAD。
 * @return 0 成功，非 0 失败。
 */
int service_link_send(uint8_t type,
                      uint8_t seq,
                      const uint8_t *payload,
                      uint16_t length);

/**
 * @brief 注册某类命令的处理函数，同类命令后注册者覆盖前者。
 * @param type 命令字。
 * @param handler 处理函数，NULL 表示注销。
 * @param context 透传给处理函数的上下文。
 * @return 0 成功，非 0 处理器表已满或命令字非法。
 */
int service_link_register_handler(uint8_t type,
                                  service_link_handler_t handler,
                                  void *context);

/**
 * @brief 注册失联回调。
 * @param handler 失联时调用的函数，NULL 表示注销。
 * @param context 透传上下文。
 */
void service_link_set_lost_handler(service_link_lost_handler_t handler,
                                   void *context);

/** @brief 查询链路状态。 @return 当前 service_link_state_t。 */
service_link_state_t service_link_get_state(void);

/** @brief 查询对端能力位图，未握手完成时为 0。 @return 能力位图。 */
uint32_t service_link_peer_capability(void);

/** @brief 取得下一个可用的发送序号。 @return 1B 序号（自增）。 */
uint8_t service_link_next_seq(void);

#endif /* SERVICE_LINK_H */
