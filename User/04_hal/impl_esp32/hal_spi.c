#include "hal_spi.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include <stddef.h>
#include <string.h>

/* ESP32-S3 SPI 后端：
 * - SPI2/SPI3 走通用 SPI 主机（SPI1 预留给 Flash）；
 * - 驱动只做阻塞式全双工写入，片选由外设驱动通过 GPIO 控制；
 * - 多个外设共享同一主机时按引用计数管理总线生命周期。
 */

#define HAL_SPI_SLOT_COUNT        2U
#define HAL_SPI_MIN_TRANSFER_SZ   4092U
#define HAL_SPI_MAX_CLOCK_HZ      80000000U

static uint8_t s_bus_ref_count[HAL_SPI_SLOT_COUNT];
static uint32_t s_bus_max_transfer[HAL_SPI_SLOT_COUNT];

static spi_host_device_t hal_spi_host(hal_spi_id_t id)
{
    switch (id)
    {
        case HAL_SPI_2: return SPI2_HOST;
        case HAL_SPI_3: return SPI3_HOST;
        default:        return SPI_HOST_MAX;
    }
}

static int hal_spi_slot(hal_spi_id_t id)
{
    switch (id)
    {
        case HAL_SPI_2: return 0;
        case HAL_SPI_3: return 1;
        default:        return -1;
    }
}

static hal_status_t hal_spi_pin(const hal_gpio_t *gpio, int *num)
{
    int pin;

    if (gpio == NULL || num == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    if (gpio->port == HAL_GPIO_PORT_DIRECT)
    {
        pin = (int)gpio->pin;
    }
    else if ((unsigned int)gpio->port <= (unsigned int)HAL_GPIO_PORT_G)
    {
        if (gpio->pin > 15U)
        {
            return HAL_STATUS_INVALID_ARGUMENT;
        }
        pin = (int)gpio->port * 16 + (int)gpio->pin;
    }
    else
    {
        return HAL_STATUS_UNSUPPORTED;
    }

    if (pin < 0 || !GPIO_IS_VALID_GPIO(pin))
    {
        return HAL_STATUS_UNSUPPORTED;
    }

    *num = pin;
    return HAL_STATUS_OK;
}

hal_status_t hal_spi_init(hal_spi_t *self,
                          const hal_spi_bus_config_t *bus_config,
                          const hal_spi_device_config_t *device_config)
{
    spi_bus_config_t bus_cfg = { 0 };
    spi_device_interface_config_t dev_cfg = { 0 };
    spi_host_device_t host;
    spi_device_handle_t device = NULL;
    hal_status_t status;
    uint32_t bus_max_transfer;
    int slot;
    int sck_num;
    int mosi_num;
    int miso_num = -1;
    uint8_t bus_created = 0U;

    if (self == NULL || bus_config == NULL || device_config == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    if (device_config->clock_hz == 0U || device_config->clock_hz > HAL_SPI_MAX_CLOCK_HZ ||
        device_config->mode > 3U || bus_config->max_transfer_bytes == 0U ||
        bus_config->max_transfer_bytes > (UINT32_MAX / 8U))
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    host = hal_spi_host(bus_config->id);
    slot = hal_spi_slot(bus_config->id);
    if (host == SPI_HOST_MAX || slot < 0)
    {
        return HAL_STATUS_UNSUPPORTED;
    }

    status = hal_spi_pin(&bus_config->sck, &sck_num);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    status = hal_spi_pin(&bus_config->mosi, &mosi_num);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    if (bus_config->miso_enabled != 0U)
    {
        status = hal_spi_pin(&bus_config->miso, &miso_num);
        if (status != HAL_STATUS_OK)
        {
            return status;
        }
    }

    bus_max_transfer = bus_config->max_transfer_bytes;
    if (bus_max_transfer < HAL_SPI_MIN_TRANSFER_SZ)
    {
        bus_max_transfer = HAL_SPI_MIN_TRANSFER_SZ;
    }

    if (s_bus_ref_count[slot] == 0U)
    {
        bus_cfg.mosi_io_num     = mosi_num;
        bus_cfg.miso_io_num     = miso_num;
        bus_cfg.sclk_io_num     = sck_num;
        bus_cfg.quadwp_io_num   = -1;
        bus_cfg.quadhd_io_num   = -1;
        bus_cfg.max_transfer_sz = (int)bus_max_transfer;
        bus_cfg.flags           = SPICOMMON_BUSFLAG_MASTER;

        if (spi_bus_initialize(host, &bus_cfg, SPI_DMA_CH_AUTO) != ESP_OK)
        {
            return HAL_STATUS_ERROR;
        }
        s_bus_max_transfer[slot] = bus_max_transfer;
        bus_created = 1U;
    }
    else if (bus_config->max_transfer_bytes > s_bus_max_transfer[slot])
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    dev_cfg.mode           = device_config->mode;
    dev_cfg.clock_speed_hz = (int)device_config->clock_hz;
    dev_cfg.spics_io_num   = -1;
    dev_cfg.queue_size     = 1;

    if (spi_bus_add_device(host, &dev_cfg, &device) != ESP_OK)
    {
        if (bus_created != 0U)
        {
            (void)spi_bus_free(host);
            s_bus_max_transfer[slot] = 0U;
        }
        return HAL_STATUS_ERROR;
    }

    s_bus_ref_count[slot]++;

    self->id                 = bus_config->id;
    self->clock_hz           = device_config->clock_hz;
    self->mode               = device_config->mode;
    self->max_transfer_bytes = bus_config->max_transfer_bytes;
    self->device             = device;
    self->initialized        = 1U;
    return HAL_STATUS_OK;
}

hal_status_t hal_spi_deinit(hal_spi_t *self)
{
    spi_host_device_t host;
    hal_status_t result = HAL_STATUS_OK;
    int slot;

    if (self == NULL || self->initialized == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    host = hal_spi_host(self->id);
    slot = hal_spi_slot(self->id);
    if (host == SPI_HOST_MAX || slot < 0)
    {
        return HAL_STATUS_UNSUPPORTED;
    }

    if (self->device != NULL)
    {
        if (spi_bus_remove_device((spi_device_handle_t)self->device) != ESP_OK)
        {
            result = HAL_STATUS_ERROR;
        }
        self->device = NULL;
    }

    if (s_bus_ref_count[slot] > 0U)
    {
        s_bus_ref_count[slot]--;
    }

    if (s_bus_ref_count[slot] == 0U)
    {
        if (spi_bus_free(host) != ESP_OK)
        {
            result = HAL_STATUS_ERROR;
        }
        s_bus_max_transfer[slot] = 0U;
    }

    self->initialized = 0U;
    return result;
}

hal_status_t hal_spi_write(hal_spi_t *self, const uint8_t *data, uint32_t length)
{
    spi_transaction_t transaction = { 0 };

    if (self == NULL || self->initialized == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    if (length == 0U)
    {
        return HAL_STATUS_OK;
    }

    if (data == NULL || length > self->max_transfer_bytes)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    transaction.length = (size_t)length * 8U;
    if (length <= sizeof(transaction.tx_data))
    {
        transaction.flags = SPI_TRANS_USE_TXDATA;
        memcpy(transaction.tx_data, data, length);
    }
    else
    {
        transaction.tx_buffer = data;
    }

    return (spi_device_polling_transmit((spi_device_handle_t)self->device, &transaction) == ESP_OK)
               ? HAL_STATUS_OK
               : HAL_STATUS_ERROR;
}

hal_status_t hal_spi_read(hal_spi_t *self, uint8_t *data, uint32_t length)
{
    uint32_t offset = 0U;

    if (self == NULL || self->initialized == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    if (length == 0U)
    {
        return HAL_STATUS_OK;
    }

    if (data == NULL || length > self->max_transfer_bytes)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    while (offset < length)
    {
        spi_transaction_t transaction = { 0 };
        uint32_t chunk = length - offset;

        if (chunk > sizeof(transaction.tx_data))
        {
            chunk = sizeof(transaction.tx_data);
        }

        transaction.length = (size_t)chunk * 8U;
        transaction.flags = SPI_TRANS_USE_TXDATA | SPI_TRANS_USE_RXDATA;
        memset(transaction.tx_data, 0xFF, chunk);
        if (spi_device_polling_transmit((spi_device_handle_t)self->device, &transaction) != ESP_OK)
        {
            return HAL_STATUS_ERROR;
        }

        memcpy(data + offset, transaction.rx_data, chunk);
        offset += chunk;
    }

    return HAL_STATUS_OK;
}
