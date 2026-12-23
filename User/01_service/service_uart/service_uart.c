#include "service_uart.h"

#include "board.h"
#include "uart.h"

#include <stddef.h>
#include <string.h>

static uart_t s_uart;
static uint8_t s_initialized;

int service_uart_init(void)
{
    uart_config_t config = { 0 };
    hal_status_t status;

    s_initialized = 0U;
    config.id = BOARD_UART_APP_ID;
    config.tx.port = BOARD_UART_APP_TX_PORT;
    config.tx.pin = BOARD_UART_APP_TX_PIN;
    config.rx.port = BOARD_UART_APP_RX_PORT;
    config.rx.pin = BOARD_UART_APP_RX_PIN;
    config.baudrate = BOARD_UART_APP_BAUDRATE;

    status = uart_init(&s_uart, &config);
    if (status != HAL_STATUS_OK)
    {
        return -1;
    }

    s_initialized = 1U;
    return 0;
}

int service_uart_send_byte(uint8_t byte)
{
    if (s_initialized == 0U)
    {
        return -1;
    }

    return (uart_send_byte(&s_uart, byte) == HAL_STATUS_OK) ? 0 : -1;
}

int service_uart_send_buffer(const uint8_t *data, uint32_t length)
{
    if (s_initialized == 0U)
    {
        return -1;
    }

    if (length == 0U)
    {
        return 0;
    }

    if (data == NULL)
    {
        return -1;
    }

    return (uart_send_buffer(&s_uart, data, length) == HAL_STATUS_OK) ? 0 : -1;
}

int service_uart_send_string(const char *text)
{
    if (text == NULL)
    {
        return -1;
    }

    return service_uart_send_buffer((const uint8_t *)text,
                                    (uint32_t)strlen(text));
}

uint32_t service_uart_available(void)
{
    if (s_initialized == 0U)
    {
        return 0U;
    }

    return uart_available(&s_uart);
}

uint8_t service_uart_char_available(void)
{
    return (service_uart_available() > 0U) ? 1U : 0U;
}

int service_uart_get_char(uint8_t *byte)
{
    if (s_initialized == 0U || byte == NULL)
    {
        return -1;
    }

    return (uart_get_char(&s_uart, byte) == HAL_STATUS_OK) ? 0 : -1;
}

uint32_t service_uart_read(uint8_t *buffer, uint32_t length)
{
    if (s_initialized == 0U)
    {
        return 0U;
    }

    return uart_read(&s_uart, buffer, length);
}
