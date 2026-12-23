#ifndef FLASH_H
#define FLASH_H

#include <stdint.h>
#include "hal_types.h"

/* ========================== 固件写入驱动（通用逻辑） ==========================
 *
 * 负责镜像长度、分片序号连续性、CRC32 累计与整镜像一致性校验，
 * 实际擦写由 04_hal/hal_api/hal_flash.h 提供，本层不感知芯片。
 * 调用链：Service_OTA -> Driver_FLASH -> HAL_FLASH
 *
 * 分片序号从 0 开始连续递增；乱序、重复、越界一律拒绝，
 * 由链路层的 ACK 让发送方决定重传（重传队列为后续扩展点）。
 * ====================================================================== */

typedef struct
{
    uint32_t image_size;    /* 期望总长度 */
    uint32_t written;       /* 已写长度 */
    uint32_t image_crc;     /* 期望 CRC32（IEEE） */
    uint32_t running_crc;   /* 累计 CRC32 */
    uint16_t last_chunk_seq;
    uint8_t  active;
    uint8_t  seq_started;
} flash_image_t;

/**
 * @brief 计算 CRC32（IEEE 802.3，初值 0xFFFFFFFF，多项式 0xEDB88320）。
 * @param crc 上一段的累计值，首段传 0xFFFFFFFFU。
 * @param data 数据起始地址。
 * @param length 数据长度。
 * @return 更新后的累计值（未做最终异或）。
 */
uint32_t flash_crc32_update(uint32_t crc, const uint8_t *data, uint32_t length);

/**
 * @brief 开始一次镜像写入。
 * @param self 镜像状态实例。
 * @param image_size 期望总长度，必须非 0。
 * @param image_crc 期望的最终 CRC32。
 * @return HAL_STATUS_OK 成功，其余为失败。
 */
hal_status_t flash_image_begin(flash_image_t *self,
                               uint32_t image_size,
                               uint32_t image_crc);

/**
 * @brief 写入一个分片。
 * @param self 镜像状态实例。
 * @param chunk_seq 分片序号，必须从 0 连续递增。
 * @param data 分片数据。
 * @param length 分片长度。
 * @return HAL_STATUS_OK 成功；乱序/越界返回 HAL_STATUS_ERROR。
 */
hal_status_t flash_image_write(flash_image_t *self,
                               uint16_t chunk_seq,
                               const uint8_t *data,
                               uint32_t length);

/**
 * @brief 结束写入：校验长度与 CRC32，成功后设置启动分区。
 * @param self 镜像状态实例。
 * @return HAL_STATUS_OK 成功，长度或 CRC 不符返回 HAL_STATUS_ERROR。
 */
hal_status_t flash_image_end(flash_image_t *self);

/**
 * @brief 放弃本次写入。
 * @param self 镜像状态实例。
 * @return HAL_STATUS_OK 成功。
 */
hal_status_t flash_image_abort(flash_image_t *self);

/**
 * @brief 确认当前应用有效，取消回滚标记（芯片不支持时视为成功）。
 * @return HAL_STATUS_OK 成功。
 */
hal_status_t flash_image_confirm_valid(void);

/**
 * @brief 请求复位使新固件生效（Service 层不直接调用 HAL）。
 */
void flash_image_reboot(void);

#endif /* FLASH_H */
