#include "uart.h"
#include <stddef.h>

/* ========================== DRIVER UART 层 ==========================
 *
 * 单生产者/单消费者环形缓冲区：ISR 写 rx_head，主循环读 rx_tail。
 * Cortex-M3 上 16 位对齐读写是原子的，不需要额外关中断。
 * ================================================================= */

static uart_t s_uart_default;

uart_t *uart_get_default(void)
{
    return &s_uart_default;
}

static void uart_rx_callback(void *context, uint8_t byte)
{
    uart_t *self = (uart_t *)context;
    uint16_t next;

    if (self == NULL)
    {
        return;
    }

    next = (uint16_t)((self->rx_head + 1U) % UART_RX_BUFFER_SIZE);
    if (next != self->rx_tail)
    {
        self->rx_buf[self->rx_head] = byte;
        self->rx_head = next;
    }
}

hal_status_t uart_init(uart_t *self, const uart_config_t *config)
{
    hal_uart_config_t hal_cfg;
    hal_status_t status;

    if (self == NULL || config == NULL || config->baudrate == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    self->rx_head = 0U;
    self->rx_tail = 0U;
    self->ready   = 0U;

    hal_cfg.id                  = config->id;
    hal_cfg.tx                  = config->tx;
    hal_cfg.rx                  = config->rx;
    hal_cfg.baudrate            = config->baudrate;
    hal_cfg.preemption_priority = config->preemption_priority;
    hal_cfg.sub_priority        = config->sub_priority;

    status = hal_uart_init(&self->hal, &hal_cfg);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    status = hal_uart_set_rx_callback(&self->hal, uart_rx_callback, self);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    self->ready = 1U;
    return HAL_STATUS_OK;
}

hal_status_t uart_send_byte(uart_t *self, uint8_t byte)
{
    if (self == NULL || self->ready == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    return hal_uart_send_byte(&self->hal, byte);
}

hal_status_t uart_send_buffer(uart_t *self, const uint8_t *buf, uint16_t len)
{
    uint16_t i;

    if (self == NULL || buf == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    for (i = 0U; i < len; i++)
    {
        if (uart_send_byte(self, buf[i]) != HAL_STATUS_OK)
        {
            return HAL_STATUS_INVALID_ARGUMENT;
        }
    }

    return HAL_STATUS_OK;
}

uint8_t uart_get_char(uart_t *self, uint8_t *ch)
{
    if (self == NULL || ch == NULL)
    {
        return 0U;
    }

    if (self->rx_head != self->rx_tail)
    {
        *ch = (uint8_t)self->rx_buf[self->rx_tail];
        self->rx_tail = (uint16_t)((self->rx_tail + 1U) % UART_RX_BUFFER_SIZE);
        return 1U;
    }

    return 0U;
}

uint8_t uart_char_available(uart_t *self)
{
    if (self == NULL)
    {
        return 0U;
    }

    return (self->rx_head != self->rx_tail) ? 1U : 0U;
}
