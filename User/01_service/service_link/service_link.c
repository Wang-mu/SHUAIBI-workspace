#include "service_link.h"

#include "service_link_config.h"
#include "comm_frame.h"
#include "comm_parser.h"
#include "comm_port.h"
#include "log.h"
#include "osal.h"
#include "service_uart.h"
#include "sys_init.h"

#include <stddef.h>

/* ========================== 链路服务实现 ==========================
 * 调用链：App -> Service_LINK -> Service_UART -> Driver_UART -> HAL
 * 协议核心只通过 comm_port 回调接入，不感知 ESP-IDF 与 FreeRTOS。
 * 重传队列暂未实现：当前只对收到的命令回 ACK，序号留给链路层扩展。
 * ================================================================ */

typedef struct
{
    uint8_t type;
    service_link_handler_t handler;
    void *context;
} link_handler_entry_t;

static comm_port_t s_port;
static comm_parser_t s_parser;
static uint8_t s_rx_batch[SERVICE_LINK_RX_BATCH];
static void *s_tx_mutex;
static link_handler_entry_t s_handlers[SERVICE_LINK_MAX_HANDLERS];
static service_link_lost_handler_t s_lost_handler;
static void *s_lost_context;

static service_link_state_t s_state;
static uint32_t s_peer_capability;
static uint32_t s_last_rx_ms;
static uint32_t s_last_heartbeat_ms;
static uint32_t s_last_handshake_ms;
static uint8_t s_seq;
static uint8_t s_initialized;

/* ------------------------- comm_port 适配 ------------------------- */

static int port_send_bytes(const uint8_t *data, uint32_t length, void *context)
{
    (void)context;
    return service_uart_send_buffer(data, length);
}

static uint32_t port_read_bytes(uint8_t *buffer, uint32_t length, void *context)
{
    (void)context;
    return service_uart_read(buffer, length);
}

static uint32_t port_get_tick_ms(void *context)
{
    (void)context;
    return osal_get_tick_ms();
}

static void port_critical(void *context, uint8_t enter)
{
    (void)context;
    if (enter != 0U)
    {
        sys_critical_enter();
    }
    else
    {
        sys_critical_exit();
    }
}

/* ------------------------- 内部工具 ------------------------- */

static void link_set_state(service_link_state_t state, uint32_t now_ms)
{
    if (s_state == state)
    {
        return;
    }

    s_state = state;
    s_last_rx_ms = now_ms;

    switch (state)
    {
    case SERVICE_LINK_READY:
        log_info("LINK: ready, peer cap=0x%08x", (unsigned int)s_peer_capability);
        break;
    case SERVICE_LINK_LOST:
        log_warn("LINK: lost, entering safe state");
        if (s_lost_handler != NULL)
        {
            s_lost_handler(s_lost_context);
        }
        break;
    case SERVICE_LINK_HANDSHAKING:
        log_info("LINK: handshaking");
        break;
    case SERVICE_LINK_DOWN:
    default:
        break;
    }
}

static int link_send_handshake(uint32_t now_ms)
{
    uint8_t payload[16U];
    uint16_t used = 0U;
    uint8_t target = COMM_TARGET_HEAD;
    int result;

    if (comm_tlv_append_u32(payload, (uint16_t)sizeof(payload), &used,
                            COMM_TLV_CAPABILITY,
                            (uint32_t)SERVICE_LINK_LOCAL_CAPABILITY) != 0)
    {
        return -1;
    }
    if (comm_tlv_append(payload, (uint16_t)sizeof(payload), &used,
                        COMM_TLV_TARGET, &target, 1U) != 0)
    {
        return -1;
    }

    result = service_link_send(COMM_TYPE_HANDSHAKE,
                               service_link_next_seq(), payload, used);
    s_last_handshake_ms = now_ms;
    if (result == 0)
    {
        link_set_state(SERVICE_LINK_HANDSHAKING, now_ms);
    }

    return result;
}

static int link_send_capability(void)
{
    uint8_t payload[8U];
    uint16_t used = 0U;

    if (comm_tlv_append_u32(payload, (uint16_t)sizeof(payload), &used,
                            COMM_TLV_CAPABILITY,
                            (uint32_t)SERVICE_LINK_LOCAL_CAPABILITY) != 0)
    {
        return -1;
    }

    return service_link_send(COMM_TYPE_CAPABILITY,
                             service_link_next_seq(), payload, used);
}

static int link_send_ack(uint8_t seq, uint8_t status)
{
    uint8_t payload[8U];
    uint16_t used = 0U;

    if (comm_tlv_append(payload, (uint16_t)sizeof(payload), &used,
                        COMM_TLV_ACK_SEQ, &seq, 1U) != 0)
    {
        return -1;
    }
    if (comm_tlv_append(payload, (uint16_t)sizeof(payload), &used,
                        COMM_TLV_STATUS_CODE, &status, 1U) != 0)
    {
        return -1;
    }

    return service_link_send(COMM_TYPE_ACK, service_link_next_seq(),
                             payload, used);
}

static uint8_t link_needs_ack(uint8_t type)
{
    switch (type)
    {
    case COMM_TYPE_COMMAND:
    case COMM_TYPE_OTA_BEGIN:
    case COMM_TYPE_OTA_DATA:
    case COMM_TYPE_OTA_END:
    case COMM_TYPE_OTA_ABORT:
        return 1U;
    default:
        return 0U;
    }
}

static service_link_handler_t link_find_handler(uint8_t type, void **context)
{
    uint8_t index;

    for (index = 0U; index < SERVICE_LINK_MAX_HANDLERS; index++)
    {
        if ((s_handlers[index].type == type)
            && (s_handlers[index].handler != NULL))
        {
            *context = s_handlers[index].context;
            return s_handlers[index].handler;
        }
    }

    return NULL;
}

/* ------------------------- 帧处理 ------------------------- */

static void link_handle_handshake(const comm_frame_t *frame, uint32_t now_ms)
{
    uint32_t capability = 0U;

    if (comm_tlv_get_u32(frame->payload, frame->length,
                         COMM_TLV_CAPABILITY, &capability) == 0)
    {
        s_peer_capability = capability;
    }

    (void)link_send_capability();
    link_set_state(SERVICE_LINK_READY, now_ms);
}

static void link_handle_capability(const comm_frame_t *frame, uint32_t now_ms)
{
    uint32_t capability = 0U;

    if (comm_tlv_get_u32(frame->payload, frame->length,
                         COMM_TLV_CAPABILITY, &capability) == 0)
    {
        s_peer_capability = capability;
    }

    if (s_state != SERVICE_LINK_READY)
    {
        link_set_state(SERVICE_LINK_READY, now_ms);
    }
}

static void link_dispatch(const comm_frame_t *frame, uint32_t now_ms)
{
    void *context = NULL;
    service_link_handler_t handler;
    uint8_t status = COMM_STATUS_OK;
    int result;

    switch (frame->type)
    {
    case COMM_TYPE_HANDSHAKE:
        link_handle_handshake(frame, now_ms);
        return;
    case COMM_TYPE_CAPABILITY:
        link_handle_capability(frame, now_ms);
        return;
    case COMM_TYPE_HEARTBEAT:
        /* 收到任何有效帧都会刷新 s_last_rx_ms，这里无需额外动作。 */
        return;
    case COMM_TYPE_ACK:
        /* 重传队列扩展点：可按 COMM_TLV_ACK_SEQ 确认已发送帧。 */
        return;
    default:
        break;
    }

    handler = link_find_handler(frame->type, &context);
    if (handler == NULL)
    {
        status = COMM_STATUS_UNSUPPORTED;
        log_debug("LINK: no handler for type 0x%02x", (unsigned int)frame->type);
    }
    else
    {
        result = handler(frame, context);
        if (result != 0)
        {
            status = (result < 0) ? COMM_STATUS_REJECTED
                                  : (uint8_t)result;
        }
    }

    if (link_needs_ack(frame->type))
    {
        (void)link_send_ack(frame->seq, status);
    }
}

/* ------------------------- 公开接口 ------------------------- */

int service_link_init(void)
{
    uint32_t now_ms = osal_get_tick_ms();

    s_port.send_bytes = port_send_bytes;
    s_port.read_bytes = port_read_bytes;
    s_port.get_tick_ms = port_get_tick_ms;
    s_port.critical = port_critical;
    s_port.context = NULL;

    comm_parser_init(&s_parser, now_ms);
    osal_status_t status = osal_mutex_create(&s_tx_mutex);
    if (status != OSAL_OK && status != OSAL_UNSUPPORTED)
    {
        log_error("LINK: mutex creation failed");
        return -1;
    }
    s_state = SERVICE_LINK_DOWN;
    s_peer_capability = 0U;
    s_last_rx_ms = now_ms;
    s_last_heartbeat_ms = now_ms;
    s_last_handshake_ms = now_ms;
    s_seq = 0U;
    s_initialized = 1U;

    (void)link_send_handshake(now_ms);
    return 0;
}

void service_link_process(uint32_t now_ms)
{
    uint32_t count;
    uint32_t index;
    comm_frame_t frame;

    if (s_initialized == 0U)
    {
        return;
    }

    /* 1) 消费串口字节流，逐字节喂解析状态机。 */
    count = s_port.read_bytes(s_rx_batch, (uint32_t)sizeof(s_rx_batch),
                              s_port.context);
    for (index = 0U; index < count; index++)
    {
        if (comm_parser_feed(&s_parser, s_rx_batch[index], now_ms,
                             &frame) == 1)
        {
            s_last_rx_ms = now_ms;
            link_dispatch(&frame, now_ms);
        }
    }

    /* 2) 半帧超时复位。 */
    (void)comm_parser_check_timeout(&s_parser, now_ms);

    /* 3) 心跳与失联判定（wrap-around 安全）。 */
    if (s_state == SERVICE_LINK_READY)
    {
        if ((uint32_t)(now_ms - s_last_rx_ms)
            > (SERVICE_LINK_HEARTBEAT_MS * SERVICE_LINK_HEARTBEAT_MISSES))
        {
            link_set_state(SERVICE_LINK_LOST, now_ms);
            /* 本轮保留 LOST，供同一任务中的 OTA 处理，下一轮再握手。 */
            return;
        }
        else if ((uint32_t)(now_ms - s_last_heartbeat_ms)
                 >= SERVICE_LINK_HEARTBEAT_MS)
        {
            s_last_heartbeat_ms = now_ms;
            (void)service_link_send(COMM_TYPE_HEARTBEAT,
                                    service_link_next_seq(), NULL, 0U);
        }
    }

    /* 4) 未完成握手时周期性重试。 */
    if ((s_state != SERVICE_LINK_READY)
        && ((uint32_t)(now_ms - s_last_handshake_ms)
            >= SERVICE_LINK_HANDSHAKE_RETRY_MS))
    {
        (void)link_send_handshake(now_ms);
    }
}

int service_link_send(uint8_t type,
                      uint8_t seq,
                      const uint8_t *payload,
                      uint16_t length)
{
    /* 组帧用栈上缓冲，每个调用互不干扰；发送用 mutex 而非关中断，
     * 因为 73B 帧在 115200 下约 6.3ms，临界区内会掐断 1ms 时基。 */
    uint8_t frame_buf[COMM_MAX_FRAME_SIZE];
    comm_frame_t frame;
    uint32_t written = 0U;
    int result;

    if (s_initialized == 0U)
    {
        return -1;
    }
    if (length > COMM_MAX_PAYLOAD)
    {
        return -1;
    }

    frame.version = COMM_PROTOCOL_VERSION;
    frame.type = type;
    frame.seq = seq;
    frame.length = length;
    frame.payload = payload;

    result = comm_frame_build(&frame, frame_buf,
                              (uint32_t)sizeof(frame_buf), &written);
    if (result != 0)
    {
        return result;
    }

    if ((s_tx_mutex != NULL)
        && (osal_mutex_lock(s_tx_mutex, SERVICE_LINK_TX_MUTEX_TIMEOUT_MS)
            != OSAL_OK))
    {
        return -1;
    }

    result = s_port.send_bytes(frame_buf, written, s_port.context);

    if (s_tx_mutex != NULL)
    {
        (void)osal_mutex_unlock(s_tx_mutex);
    }

    return result;
}

int service_link_register_handler(uint8_t type,
                                  service_link_handler_t handler,
                                  void *context)
{
    uint8_t index;
    uint8_t free_slot = SERVICE_LINK_MAX_HANDLERS;

    if (!comm_type_is_valid(type))
    {
        return -1;
    }

    for (index = 0U; index < SERVICE_LINK_MAX_HANDLERS; index++)
    {
        if ((s_handlers[index].type == type)
            && (s_handlers[index].handler != NULL))
        {
            s_handlers[index].handler = handler;
            s_handlers[index].context = context;
            return 0;
        }
        if ((s_handlers[index].handler == NULL)
            && (free_slot == SERVICE_LINK_MAX_HANDLERS))
        {
            free_slot = index;
        }
    }

    if ((handler == NULL) || (free_slot == SERVICE_LINK_MAX_HANDLERS))
    {
        return -1;
    }

    s_handlers[free_slot].type = type;
    s_handlers[free_slot].handler = handler;
    s_handlers[free_slot].context = context;
    return 0;
}

void service_link_set_lost_handler(service_link_lost_handler_t handler,
                                   void *context)
{
    s_lost_handler = handler;
    s_lost_context = context;
}

service_link_state_t service_link_get_state(void)
{
    return s_state;
}

uint32_t service_link_peer_capability(void)
{
    return s_peer_capability;
}

uint8_t service_link_next_seq(void)
{
    uint8_t seq;

    /* 临界区只包住极短的自增，符合 comm_port.critical 的语义。 */
    if (s_port.critical != NULL)
    {
        s_port.critical(s_port.context, 1U);
    }
    s_seq++;
    seq = s_seq;
    if (s_port.critical != NULL)
    {
        s_port.critical(s_port.context, 0U);
    }

    return seq;
}
