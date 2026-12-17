#ifndef HAL_SPI_H
#define HAL_SPI_H

#include <stdint.h>
#include "hal_gpio.h"
#include "hal_types.h"

/* ========================== HAL SPI 接口（芯片无关） ==========================
 *
 * 位置：04_hal/hal_api/，不包含任何具体芯片头文件。
 * 实现：04_hal/impl_<chip>/hal_spi.c。
 * 引脚、主机实例与时钟全部由配置传入；片选（CS）由外设驱动自行控制，
 * 以便在命令/数据阶段保持一次完整事务。
 * ============================================================================ */

typedef enum
{
    HAL_SPI_2 = 0,
    HAL_SPI_3
} hal_spi_id_t;

typedef struct
{
    hal_spi_id_t id;
    hal_gpio_t sck;
    hal_gpio_t mosi;
    hal_gpio_t miso;
    uint8_t miso_enabled;
    uint32_t max_transfer_bytes;
} hal_spi_bus_config_t;

typedef struct
{
    uint32_t clock_hz;
    uint8_t mode;
} hal_spi_device_config_t;

typedef struct
{
    hal_spi_id_t id;
    uint32_t clock_hz;
    uint8_t mode;
    uint32_t max_transfer_bytes;
    uint8_t initialized;
    void *device;
} hal_spi_t;

/**
 * @brief 初始化 SPI 主机与外设。
 * @param self 句柄指针，不能为 NULL。
 * @param bus_config 总线与引脚配置，不能为 NULL。
 * @param device_config 时钟与模式配置，不能为 NULL。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t hal_spi_init(hal_spi_t *self,
                          const hal_spi_bus_config_t *bus_config,
                          const hal_spi_device_config_t *device_config);

/**
 * @brief 释放 SPI 外设；总线引用归零后释放主机。
 * @param self 句柄指针，不能为 NULL。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t hal_spi_deinit(hal_spi_t *self);

/**
 * @brief 阻塞发送一段数据。
 * @param self 已初始化的句柄指针。
 * @param data 待发送缓冲区；length 为 0 时可为 NULL。
 * @param length 发送字节数，不得超过总线的 max_transfer_bytes。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t hal_spi_write(hal_spi_t *self, const uint8_t *data, uint32_t length);

/**
 * @brief 阻塞读取一段数据，发送 0xFF 提供时钟。
 * @param self 已初始化的句柄指针。
 * @param data 接收缓冲区，不能为 NULL。
 * @param length 读取字节数，不得超过总线的 max_transfer_bytes。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t hal_spi_read(hal_spi_t *self, uint8_t *data, uint32_t length);

#endif /* HAL_SPI_H */
