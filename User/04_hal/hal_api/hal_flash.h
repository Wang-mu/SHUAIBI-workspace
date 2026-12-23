#ifndef HAL_FLASH_H
#define HAL_FLASH_H

#include <stdint.h>
#include "hal_types.h"

/* ====================== HAL 固件写入接口（芯片无关） ======================
 *
 * 位置：04_hal/hal_api/，不包含任何具体芯片头文件。
 * 实现：04_hal/impl_<chip>/hal_flash.c。
 *
 * ESP32 实现映射到 esp_ota_*（写下一个 OTA 分区 + 设置启动分区）；
 * STM32 裸机实现可映射到内部 Flash 暂存区擦写 + 置升级标志 + 软复位。
 * 03_driver/flash/ 只调用本接口，不直接 include 厂商头文件。
 * ==================================================================== */

/**
 * @brief 开始一次固件写入，准备暂存/更新分区。
 * @param image_size 期望写入的镜像总长度（字节），0 表示未知。
 * @return HAL_STATUS_OK 成功；HAL_STATUS_UNSUPPORTED 表示无可用更新分区。
 */
hal_status_t hal_flash_ota_begin(uint32_t image_size);

/**
 * @brief 追加写入一段镜像数据，可多次调用。
 * @param data 数据起始地址。
 * @param length 数据长度。
 * @return HAL_STATUS_OK 成功，其余为失败。
 */
hal_status_t hal_flash_ota_write(const uint8_t *data, uint32_t length);

/**
 * @brief 结束写入并校验镜像，成功后设置为下次启动分区。
 * @return HAL_STATUS_OK 成功，镜像不合法时返回 HAL_STATUS_ERROR。
 */
hal_status_t hal_flash_ota_end(void);

/**
 * @brief 放弃本次写入，不改变启动分区。
 * @return HAL_STATUS_OK 成功。
 */
hal_status_t hal_flash_ota_abort(void);

/**
 * @brief 确认当前应用有效，取消回滚（若芯片支持）。
 * @return HAL_STATUS_OK 成功，不支持时返回 HAL_STATUS_UNSUPPORTED。
 */
hal_status_t hal_flash_ota_mark_valid(void);

/**
 * @brief 请求系统复位，使新固件生效。正常情况不返回。
 */
void hal_flash_system_restart(void);

#endif /* HAL_FLASH_H */
