#ifndef UART_H
#define UART_H

#include <stdint.h>
#include <stdatomic.h>
#include "hal_uart.h"

/* ============================= 通用串口驱动 =============================
 *
 * 发送直接调用 HAL；接收由 HAL 回调写入单生产者/单消费者环形缓冲，
 * 上层通过 available / get_char / read 读取，不依赖具体芯片或 FreeRTOS。
 * 每个 HAL 串口实例只应绑定一个 uart_t。
 * ====================================================================== */

#ifndef UART_RX_BUFFER_SIZE
#define UART_RX_BUFFER_SIZE 1024U
#endif

typedef struct
{
    hal_uart_id_t id;
    hal_gpio_t tx;
    hal_gpio_t rx;
    uint32_t baudrate;
} uart_config_t;

typedef struct
{
    hal_uart_t hal;
    _Atomic uint32_t rx_head;
    _Atomic uint32_t rx_tail;
    uint8_t rx_buffer[UART_RX_BUFFER_SIZE];
} uart_t;

hal_status_t uart_init(uart_t *self, const uart_config_t *config);
hal_status_t uart_send_byte(uart_t *self, uint8_t byte);
hal_status_t uart_send_buffer(uart_t *self,
                              const uint8_t *data,
                              uint32_t length);
uint32_t uart_available(const uart_t *self);
uint8_t uart_char_available(const uart_t *self);
hal_status_t uart_get_char(uart_t *self, uint8_t *byte);
uint32_t uart_read(uart_t *self, uint8_t *buffer, uint32_t length);

#endif /* UART_H */
