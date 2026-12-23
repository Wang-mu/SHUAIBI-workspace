#ifndef SERVICE_LINK_CONFIG_H
#define SERVICE_LINK_CONFIG_H

#include "comm_protocol.h"

/* ============================ 链路服务配置 ============================ */
/* 心跳周期（毫秒）：任意有效帧都会刷新接收时间。 */
#ifndef SERVICE_LINK_HEARTBEAT_MS
#define SERVICE_LINK_HEARTBEAT_MS        300U
#endif

/* 连续多少次心跳超时判定为失联。 */
#ifndef SERVICE_LINK_HEARTBEAT_MISSES
#define SERVICE_LINK_HEARTBEAT_MISSES     3U
#endif

/* DOWN / LOST 状态下重发握手的周期（毫秒）。 */
#ifndef SERVICE_LINK_HANDSHAKE_RETRY_MS
#define SERVICE_LINK_HANDSHAKE_RETRY_MS  500U
#endif

/* 每次 process 最多从串口取多少字节喂解析器，限制单次处理量。 */
#ifndef SERVICE_LINK_RX_BATCH
#define SERVICE_LINK_RX_BATCH            128U
#endif

/* 可注册的命令处理器数量。 */
#ifndef SERVICE_LINK_MAX_HANDLERS
#define SERVICE_LINK_MAX_HANDLERS        8U
#endif

/* 发送互斥量等待上限（毫秒）：用 mutex 而非关中断，
 * 避免 73B 帧的 UART 发送阻塞 1ms 时基与 FreeRTOS tick。 */
#ifndef SERVICE_LINK_TX_MUTEX_TIMEOUT_MS
#define SERVICE_LINK_TX_MUTEX_TIMEOUT_MS 50U
#endif

/* 本端能力位图：头侧有屏幕、支持 OTA；身子侧应覆盖为电机/编码器等。 */
#ifndef SERVICE_LINK_LOCAL_CAPABILITY
#define SERVICE_LINK_LOCAL_CAPABILITY \
    (COMM_CAP_DISPLAY | COMM_CAP_OTA)
#endif

#endif /* SERVICE_LINK_CONFIG_H */
