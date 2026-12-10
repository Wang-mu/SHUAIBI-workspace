#include "hal_uart.h"
#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_rom_uart.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stddef.h>

/* ESP32 UART 后端：
 * - UART0 由 ESP-IDF 控制台占用，这里只改引脚/参数，不安装驱动、不抢 RX；
 * - UART1/UART2 安装驱动，并由独立任务把收到的字节送给上层回调。
 */

#define HAL_UART_SLOT_COUNT   3
#define HAL_UART_RX_STACK     3072U
#define HAL_UART_RX_BUF       1024U

static uint8_t s_driver_installed[HAL_UART_SLOT_COUNT];
static uint8_t s_rx_task_started[HAL_UART_SLOT_COUNT];

static uart_port_t hal_uart_port(hal_uart_id_t id)
{
    switch (id)
    {
        case HAL_UART_0: return UART_NUM_0;
        case HAL_UART_1: return UART_NUM_1;
        case HAL_UART_2: return UART_NUM_2;
        default:         return UART_NUM_MAX;
    }
}

static hal_status_t hal_uart_pin(const hal_gpio_t *gpio, int *num)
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

static void hal_uart_rx_task(void *argument)
{
    hal_uart_t *self = (hal_uart_t *)argument;
    uart_port_t port = hal_uart_port(self->id);
    uint8_t buffer[64];

    for (;;)
    {
        int length = uart_read_bytes(port, buffer, sizeof(buffer), pdMS_TO_TICKS(20));

        for (int i = 0; i < length; i++)
        {
            if (self->rx_callback != NULL)
            {
                self->rx_callback(self->rx_context, buffer[i]);
            }
        }
    }
}

hal_status_t hal_uart_init(hal_uart_t *self, const hal_uart_config_t *config)
{
    uart_config_t uart_cfg = { 0 };
    uart_port_t port;
    int tx_num;
    int rx_num;
    hal_status_t status;
    int slot;

    if (self == NULL || config == NULL || config->baudrate == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    port = hal_uart_port(config->id);
    slot = (int)config->id;
    if (port == UART_NUM_MAX || slot < 0 || slot >= HAL_UART_SLOT_COUNT)
    {
        return HAL_STATUS_UNSUPPORTED;
    }

    status = hal_uart_pin(&config->tx, &tx_num);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    status = hal_uart_pin(&config->rx, &rx_num);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    uart_cfg.baud_rate  = (int)config->baudrate;
    uart_cfg.data_bits  = UART_DATA_8_BITS;
    uart_cfg.parity     = UART_PARITY_DISABLE;
    uart_cfg.stop_bits  = UART_STOP_BITS_1;
    uart_cfg.flow_ctrl  = UART_HW_FLOWCTRL_DISABLE;
    uart_cfg.source_clk = UART_SCLK_DEFAULT;

    if (uart_param_config(port, &uart_cfg) != ESP_OK)
    {
        return HAL_STATUS_ERROR;
    }

    if (uart_set_pin(port, tx_num, rx_num, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE) != ESP_OK)
    {
        return HAL_STATUS_ERROR;
    }

    if (port != UART_NUM_0 && s_driver_installed[slot] == 0U)
    {
        if (uart_driver_install(port, HAL_UART_RX_BUF, 0, 0, NULL, 0) != ESP_OK)
        {
            return HAL_STATUS_ERROR;
        }
        s_driver_installed[slot] = 1U;
    }

    self->id          = config->id;
    self->initialized = 1U;
    return HAL_STATUS_OK;
}

hal_status_t hal_uart_send_byte(hal_uart_t *self, uint8_t byte)
{
    uart_port_t port;

    if (self == NULL || self->initialized == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    port = hal_uart_port(self->id);
    if (port == UART_NUM_MAX)
    {
        return HAL_STATUS_UNSUPPORTED;
    }

    if (port == UART_NUM_0)
    {
        /* 控制台口直接走 ROM 输出，避免和 ESP-IDF 的 stdio 互相干扰 */
        esp_rom_output_tx_one_char(byte);
        return HAL_STATUS_OK;
    }

    return (uart_write_bytes(port, &byte, 1) == 1) ? HAL_STATUS_OK : HAL_STATUS_ERROR;
}

hal_status_t hal_uart_receive_byte(hal_uart_t *self, uint8_t *byte)
{
    uart_port_t port;

    if (self == NULL || byte == NULL || self->initialized == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    port = hal_uart_port(self->id);
    if (port == UART_NUM_MAX || port == UART_NUM_0)
    {
        return HAL_STATUS_UNSUPPORTED;
    }

    return (uart_read_bytes(port, byte, 1, 0) == 1) ? HAL_STATUS_OK : HAL_STATUS_TIMEOUT;
}

hal_status_t hal_uart_set_rx_callback(hal_uart_t *self,
                                      hal_uart_rx_callback_t callback,
                                      void *context)
{
    int slot;

    if (self == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    self->rx_callback = callback;
    self->rx_context  = context;

    slot = (int)self->id;
    if (slot < 0 || slot >= HAL_UART_SLOT_COUNT)
    {
        return HAL_STATUS_UNSUPPORTED;
    }

    if (self->id != HAL_UART_0 && callback != NULL && s_rx_task_started[slot] == 0U)
    {
        if (xTaskCreate(hal_uart_rx_task, "uart_rx", HAL_UART_RX_STACK, self, 10, NULL) != pdPASS)
        {
            return HAL_STATUS_ERROR;
        }
        s_rx_task_started[slot] = 1U;
    }

    return HAL_STATUS_OK;
}
