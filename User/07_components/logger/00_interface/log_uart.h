#ifndef LOG_UART_H
#define LOG_UART_H

#include <stdint.h>

/* 日志 UART 后端：把 printf/fputc 的输出绑定到任意字节写函数。
 * Logger 因此不直接 include UART Driver，也不依赖具体引脚。 */
typedef void (*log_uart_write_byte_t)(uint8_t byte);

void log_uart_init(log_uart_write_byte_t write_byte);

#endif
