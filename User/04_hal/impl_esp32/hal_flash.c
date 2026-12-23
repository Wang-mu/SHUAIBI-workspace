#include "hal_flash.h"

#include "esp_err.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "esp_system.h"

#include <stddef.h>

/* ESP32 OTA 后端：
 * - 写 esp_ota_get_next_update_partition() 返回的分区，当前运行分区不动；
 * - esp_ota_begin 传入确定长度，写入量与镜像校验由 IDF 在 esp_ota_end 完成；
 * - esp_ota_set_boot_partition 设置 otadata，复位后由二级 bootloader 切换。
 * 需要 main/CMakeLists.txt 的 REQUIRES 包含 app_update，
 * 以及自定义分区表（ota_0 / ota_1 / otadata）。
 */

static esp_ota_handle_t s_ota_handle;
static const esp_partition_t *s_update_partition;
static uint8_t s_in_progress;

hal_status_t hal_flash_ota_begin(uint32_t image_size)
{
    esp_err_t result;

    if (s_in_progress != 0U)
    {
        return HAL_STATUS_ERROR;
    }

    s_update_partition = esp_ota_get_next_update_partition(NULL);
    if (s_update_partition == NULL)
    {
        return HAL_STATUS_UNSUPPORTED;
    }

    result = esp_ota_begin(s_update_partition, (int)image_size, &s_ota_handle);
    if (result != ESP_OK)
    {
        return HAL_STATUS_ERROR;
    }

    s_in_progress = 1U;
    return HAL_STATUS_OK;
}

hal_status_t hal_flash_ota_write(const uint8_t *data, uint32_t length)
{
    esp_err_t result;

    if ((s_in_progress == 0U) || (data == NULL))
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }
    if (length == 0U)
    {
        return HAL_STATUS_OK;
    }

    result = esp_ota_write(s_ota_handle, data, length);
    return (result == ESP_OK) ? HAL_STATUS_OK : HAL_STATUS_ERROR;
}

hal_status_t hal_flash_ota_end(void)
{
    esp_err_t result;

    if (s_in_progress == 0U)
    {
        return HAL_STATUS_ERROR;
    }

    result = esp_ota_end(s_ota_handle);
    s_in_progress = 0U;
    if (result != ESP_OK)
    {
        return HAL_STATUS_ERROR;
    }

    result = esp_ota_set_boot_partition(s_update_partition);
    return (result == ESP_OK) ? HAL_STATUS_OK : HAL_STATUS_ERROR;
}

hal_status_t hal_flash_ota_abort(void)
{
    if (s_in_progress == 0U)
    {
        return HAL_STATUS_OK;
    }

    (void)esp_ota_abort(s_ota_handle);
    s_in_progress = 0U;
    s_update_partition = NULL;
    return HAL_STATUS_OK;
}

hal_status_t hal_flash_ota_mark_valid(void)
{
    esp_err_t result = esp_ota_mark_app_valid_cancel_rollback();

    if ((result == ESP_ERR_NOT_SUPPORTED) || (result == ESP_ERR_INVALID_STATE))
    {
        return HAL_STATUS_UNSUPPORTED;
    }
    return (result == ESP_OK) ? HAL_STATUS_OK : HAL_STATUS_ERROR;
}

void hal_flash_system_restart(void)
{
    esp_restart();
}
