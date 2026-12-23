#include "service_ota.h"

#include "service_ota_config.h"
#include "comm_frame.h"
#include "comm_protocol.h"
#include "flash.h"
#include "log.h"
#include "osal.h"
#include "service_link.h"

#include <stddef.h>

/* ========================== OTA 服务实现 ==========================
 * 帧类型与 TLV 全部来自 comm_protocol.h，与头身控制命令共用一条
 * UART1 链路、同一份 CRC16 和 seq/ACK 机制，不另开升级协议。
 * ================================================================ */

static flash_image_t s_image;
static service_ota_status_t s_status;
static uint32_t s_reboot_at_ms;
static uint8_t s_enabled;
static uint8_t s_initialized;

static int ota_target_is_local(const comm_frame_t *frame)
{
    const uint8_t *target = NULL;
    uint8_t target_len = 0U;

    if (comm_tlv_find(frame->payload, frame->length,
                      COMM_TLV_TARGET, &target, &target_len) != 0)
    {
        return 1; /* 未指定目标时按本设备处理 */
    }
    if ((target_len == 1U) && (target[0] != COMM_TARGET_HEAD))
    {
        return 0; /* 身子固件的 UART1 转发为后续扩展点 */
    }

    return 1;
}

static int ota_on_begin(const comm_frame_t *frame, void *context)
{
    uint32_t image_size = 0U;
    uint32_t image_crc = 0U;

    (void)context;

    if ((s_initialized == 0U) || (s_enabled == 0U)
        || (service_link_get_state() != SERVICE_LINK_READY))
    {
        return COMM_STATUS_REJECTED;
    }
    if (s_status != SERVICE_OTA_IDLE)
    {
        return COMM_STATUS_BUSY;
    }
    if (!ota_target_is_local(frame))
    {
        log_warn("OTA: target is body, forwarding not implemented");
        return COMM_STATUS_UNSUPPORTED;
    }
    if ((comm_tlv_get_u32(frame->payload, frame->length,
                          COMM_TLV_OTA_IMAGE_SIZE, &image_size) != 0)
        || (comm_tlv_get_u32(frame->payload, frame->length,
                             COMM_TLV_OTA_IMAGE_CRC, &image_crc) != 0))
    {
        return COMM_STATUS_REJECTED;
    }
    if ((image_size == 0U) || (image_size > SERVICE_OTA_MAX_IMAGE_SIZE))
    {
        return COMM_STATUS_REJECTED;
    }
    if (flash_image_begin(&s_image, image_size, image_crc) != HAL_STATUS_OK)
    {
        s_status = SERVICE_OTA_ERROR;
        log_error("OTA: begin failed");
        return COMM_STATUS_REJECTED;
    }

    s_status = SERVICE_OTA_RECEIVING;
    s_reboot_at_ms = 0U;
    log_info("OTA: begin size=%u crc=0x%08x",
             (unsigned int)image_size, (unsigned int)image_crc);
    return COMM_STATUS_OK;
}

static int ota_on_data(const comm_frame_t *frame, void *context)
{
    const uint8_t *chunk = NULL;
    uint8_t chunk_len = 0U;
    uint16_t chunk_seq = 0U;

    (void)context;

    if (s_status != SERVICE_OTA_RECEIVING)
    {
        return COMM_STATUS_REJECTED;
    }
    if (comm_tlv_get_u16(frame->payload, frame->length,
                         COMM_TLV_OTA_CHUNK_SEQ, &chunk_seq) != 0)
    {
        return COMM_STATUS_SEQ_ERROR;
    }
    if (comm_tlv_find(frame->payload, frame->length,
                      COMM_TLV_OTA_CHUNK_DATA, &chunk, &chunk_len) != 0)
    {
        return COMM_STATUS_REJECTED;
    }
    if ((chunk_len == 0U) || (chunk_len > SERVICE_OTA_MAX_CHUNK))
    {
        return COMM_STATUS_REJECTED;
    }
    if (flash_image_write(&s_image, chunk_seq, chunk, chunk_len)
        != HAL_STATUS_OK)
    {
        log_warn("OTA: chunk %u rejected", (unsigned int)chunk_seq);
        return COMM_STATUS_SEQ_ERROR;
    }

    return COMM_STATUS_OK;
}

static int ota_on_end(const comm_frame_t *frame, void *context)
{
    (void)frame;
    (void)context;

    if (s_status != SERVICE_OTA_RECEIVING)
    {
        return COMM_STATUS_REJECTED;
    }
    if (flash_image_end(&s_image) != HAL_STATUS_OK)
    {
        s_status = SERVICE_OTA_ERROR;
        log_error("OTA: image verify failed");
        return COMM_STATUS_CRC_ERROR;
    }

    s_status = SERVICE_OTA_READY;
    s_reboot_at_ms = osal_get_tick_ms() + SERVICE_OTA_REBOOT_DELAY_MS;
    log_info("OTA: image ok, reboot pending");
    return COMM_STATUS_OK;
}

static int ota_on_abort(const comm_frame_t *frame, void *context)
{
    (void)frame;
    (void)context;

    if (s_status == SERVICE_OTA_READY)
    {
        return COMM_STATUS_REJECTED; /* 启动分区已切换，保留复位计划。 */
    }
    service_ota_abort();
    service_ota_start();
    log_info("OTA: aborted");
    return COMM_STATUS_OK;
}

int service_ota_init(void)
{
    if (service_link_register_handler(COMM_TYPE_OTA_BEGIN,
                                      ota_on_begin, NULL) != 0)
    {
        return -1;
    }
    if (service_link_register_handler(COMM_TYPE_OTA_DATA,
                                      ota_on_data, NULL) != 0)
    {
        return -1;
    }
    if (service_link_register_handler(COMM_TYPE_OTA_END,
                                      ota_on_end, NULL) != 0)
    {
        return -1;
    }
    if (service_link_register_handler(COMM_TYPE_OTA_ABORT,
                                      ota_on_abort, NULL) != 0)
    {
        return -1;
    }

    s_status = SERVICE_OTA_IDLE;
    s_reboot_at_ms = 0U;
    s_enabled = 1U;
    s_initialized = 1U;

    /* 启动后确认当前应用有效，取消可能的回滚标记。 */
    if (flash_image_confirm_valid() != HAL_STATUS_OK)
    {
        s_enabled = 0U;
        s_initialized = 0U;
        log_error("OTA: failed to confirm running image");
        return -1;
    }
    return 0;
}

void service_ota_start(void)
{
    s_enabled = 1U;
}

void service_ota_process(uint32_t now_ms)
{
    if (s_initialized == 0U)
    {
        return;
    }

    /* 升级中链路失联：不能让半截镜像留在暂存区。 */
    if ((s_status == SERVICE_OTA_RECEIVING)
        && (service_link_get_state() != SERVICE_LINK_READY))
    {
        log_warn("OTA: link lost, aborting");
        service_ota_abort();
        service_ota_start(); /* BEGIN 仍要求链路已重新握手。 */
    }

    /* wrap-around 安全的"已到复位时刻"判定。 */
    if ((s_status == SERVICE_OTA_READY)
        && ((uint32_t)(now_ms - s_reboot_at_ms) < (0xFFFFFFFFU / 2U)))
    {
        log_info("OTA: restarting");
        flash_image_reboot();
    }
}

void service_ota_abort(void)
{
    (void)flash_image_abort(&s_image);
    s_status = SERVICE_OTA_IDLE;
    s_reboot_at_ms = 0U;
    s_enabled = 0U;
}

service_ota_status_t service_ota_get_status(void)
{
    return s_status;
}
