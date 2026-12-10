#ifndef DRIVER_UART_H
#define DRIVER_UART_H

#include <stdint.h>
#include "hal_types.h"
#include "hal_uart.h"

/* ========================== DRIVER UART 层 ==========================
 *
 * 职责：管理一个 UART 实例的收发、接收环形缓冲和初始化配置。
 * 所有硬件操作委托给 HAL_UART_*，不直接访问 STM32 寄存器。
 *
 * 调用链：APP / Service → Driver_UART → HAL_UART → STM32 标准库
 * ================================================================= */

#define UART_RX_BUFFER_SIZE  64U

typedef struct
{
    hal_uart_id_t id;
    hal_gpio_t tx;
    hal_gpio_t rx;
    uint32_t baudrate;
    uint8_t preemption_priority;
    uint8_t sub_priority;
} uart_config_t;

typedef struct
{
    hal_uart_t hal;
    volatile uint8_t rx_buf[UART_RX_BUFFER_SIZE];
    volatile uint16_t rx_head;
    volatile uint16_t rx_tail;
    uint8_t ready;
} uart_t;

uart_t *uart_get_default(void);
hal_status_t uart_init(uart_t *self, const uart_config_t *config);
hal_status_t uart_send_byte(uart_t *self, uint8_t byte);
hal_status_t uart_send_buffer(uart_t *self, const uint8_t *buf, uint16_t len);
uint8_t     uart_get_char(uart_t *self, uint8_t *ch);
uint8_t     uart_char_available(uart_t *self);

#endif
