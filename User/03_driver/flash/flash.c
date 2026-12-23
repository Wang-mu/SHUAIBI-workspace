#include "flash.h"

#include "hal_flash.h"

#include <stddef.h>

uint32_t flash_crc32_update(uint32_t crc, const uint8_t *data, uint32_t length)
{
    uint32_t index;
    uint32_t bit;

    if (data == NULL)
    {
        return crc;
    }

    for (index = 0U; index < length; index++)
    {
        crc ^= (uint32_t)data[index];
        for (bit = 0U; bit < 8U; bit++)
        {
            if ((crc & 1U) != 0U)
            {
                crc = (crc >> 1) ^ 0xEDB88320UL;
            }
            else
            {
                crc >>= 1;
            }
        }
    }

    return crc;
}

hal_status_t flash_image_begin(flash_image_t *self,
                               uint32_t image_size,
                               uint32_t image_crc)
{
    hal_status_t status;

    if ((self == NULL) || (image_size == 0U))
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }
    if (self->active != 0U)
    {
        return HAL_STATUS_ERROR;
    }

    status = hal_flash_ota_begin(image_size);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    self->image_size = image_size;
    self->written = 0U;
    self->image_crc = image_crc;
    self->running_crc = 0xFFFFFFFFU;
    self->last_chunk_seq = 0U;
    self->seq_started = 0U;
    self->active = 1U;

    return HAL_STATUS_OK;
}

hal_status_t flash_image_write(flash_image_t *self,
                               uint16_t chunk_seq,
                               const uint8_t *data,
                               uint32_t length)
{
    hal_status_t status;
    uint16_t expected_seq;

    if ((self == NULL) || (data == NULL) || (length == 0U))
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }
    if (self->active == 0U)
    {
        return HAL_STATUS_ERROR;
    }

    expected_seq = (self->seq_started == 0U)
                 ? 0U
                 : (uint16_t)(self->last_chunk_seq + 1U);
    if (chunk_seq != expected_seq)
    {
        return HAL_STATUS_ERROR; /* 乱序或重复分片 */
    }
    if (length > (self->image_size - self->written))
    {
        return HAL_STATUS_ERROR; /* 超出镜像总长度 */
    }

    status = hal_flash_ota_write(data, length);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    self->running_crc = flash_crc32_update(self->running_crc, data, length);
    self->written += length;
    self->last_chunk_seq = chunk_seq;
    self->seq_started = 1U;

    return HAL_STATUS_OK;
}

hal_status_t flash_image_end(flash_image_t *self)
{
    uint32_t final_crc;

    if ((self == NULL) || (self->active == 0U))
    {
        return HAL_STATUS_ERROR;
    }
    if (self->written != self->image_size)
    {
        (void)flash_image_abort(self);
        return HAL_STATUS_ERROR;
    }

    final_crc = self->running_crc ^ 0xFFFFFFFFU;
    if (final_crc != self->image_crc)
    {
        (void)flash_image_abort(self);
        return HAL_STATUS_ERROR;
    }

    self->active = 0U;
    return hal_flash_ota_end();
}

hal_status_t flash_image_abort(flash_image_t *self)
{
    if (self == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    if (self->active != 0U)
    {
        self->active = 0U;
        self->written = 0U;
        return hal_flash_ota_abort();
    }

    return HAL_STATUS_OK;
}

hal_status_t flash_image_confirm_valid(void)
{
    hal_status_t status = hal_flash_ota_mark_valid();

    return (status == HAL_STATUS_UNSUPPORTED) ? HAL_STATUS_OK : status;
}

void flash_image_reboot(void)
{
    hal_flash_system_restart();
}
