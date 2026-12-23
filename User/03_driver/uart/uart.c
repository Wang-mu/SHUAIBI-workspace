#include "uart.h"

#include <stddef.h>

_Static_assert((UART_RX_BUFFER_SIZE >= 2U) && (UART_RX_BUFFER_SIZE <= 65535U),
               "UART_RX_BUFFER_SIZE must be between 2 and 65535");

static void uart_rx_callback(void *context, uint8_t byte)
{
    uart_t *self = (uart_t *)context;
    uint32_t head;
    uint32_t tail;
    uint32_t next;

    if (self == NULL)
    {
        return;
    }

    head = atomic_load_explicit(&self->rx_head, memory_order_relaxed);
    tail = atomic_load_explicit(&self->rx_tail, memory_order_acquire);
    next = (head + 1U) % UART_RX_BUFFER_SIZE;

    if (next != tail)
    {
        self->rx_buffer[head] = byte;
        atomic_store_explicit(&self->rx_head, next, memory_order_release);
    }
}

hal_status_t uart_init(uart_t *self, const uart_config_t *config)
{
    hal_uart_config_t hal_config = { 0 };
    hal_status_t status;

    if (self == NULL || config == NULL || config->baudrate == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    atomic_init(&self->rx_head, 0U);
    atomic_init(&self->rx_tail, 0U);
    self->hal.rx_callback = NULL;
    self->hal.rx_context = NULL;
    self->hal.initialized = 0U;

    hal_config.id = config->id;
    hal_config.tx = config->tx;
    hal_config.rx = config->rx;
    hal_config.baudrate = config->baudrate;

    status = hal_uart_init(&self->hal, &hal_config);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    status = hal_uart_set_rx_callback(&self->hal, uart_rx_callback, self);
    if (status != HAL_STATUS_OK)
    {
        self->hal.initialized = 0U;
        return status;
    }

    return HAL_STATUS_OK;
}

hal_status_t uart_send_byte(uart_t *self, uint8_t byte)
{
    if (self == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    return hal_uart_send_byte(&self->hal, byte);
}

hal_status_t uart_send_buffer(uart_t *self,
                              const uint8_t *data,
                              uint32_t length)
{
    uint32_t index;

    if (self == NULL || ((data == NULL) && (length > 0U)))
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    for (index = 0U; index < length; index++)
    {
        hal_status_t status = hal_uart_send_byte(&self->hal, data[index]);

        if (status != HAL_STATUS_OK)
        {
            return status;
        }
    }

    return HAL_STATUS_OK;
}

uint32_t uart_available(const uart_t *self)
{
    uint32_t head;
    uint32_t tail;

    if (self == NULL)
    {
        return 0U;
    }

    head = atomic_load_explicit(&self->rx_head, memory_order_acquire);
    tail = atomic_load_explicit(&self->rx_tail, memory_order_relaxed);
    return (head + UART_RX_BUFFER_SIZE - tail) % UART_RX_BUFFER_SIZE;
}

uint8_t uart_char_available(const uart_t *self)
{
    return (uart_available(self) > 0U) ? 1U : 0U;
}

hal_status_t uart_get_char(uart_t *self, uint8_t *byte)
{
    uint32_t head;
    uint32_t tail;

    if (self == NULL || byte == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    head = atomic_load_explicit(&self->rx_head, memory_order_acquire);
    tail = atomic_load_explicit(&self->rx_tail, memory_order_relaxed);

    if (head == tail)
    {
        return HAL_STATUS_TIMEOUT;
    }

    *byte = self->rx_buffer[tail];
    atomic_store_explicit(&self->rx_tail,
                          (tail + 1U) % UART_RX_BUFFER_SIZE,
                          memory_order_release);
    return HAL_STATUS_OK;
}

uint32_t uart_read(uart_t *self, uint8_t *buffer, uint32_t length)
{
    uint32_t count = 0U;

    if (self == NULL || buffer == NULL)
    {
        return 0U;
    }

    while (count < length)
    {
        if (uart_get_char(self, &buffer[count]) != HAL_STATUS_OK)
        {
            break;
        }
        count++;
    }

    return count;
}
