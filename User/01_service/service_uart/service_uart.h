#ifndef SERVICE_UART_H
#define SERVICE_UART_H

#include <stdint.h>

/* ========================== 业务串口服务 ==========================
 *
 * 封装板级业务串口，App 只调用本服务，不直接接触 UART 驱动或 HAL。
 * 默认使用 UART1：TX=GPIO17，RX=GPIO18，115200 8N1。
 * 串口 0 留给日志和下载，不在本服务中使用。
 * 返回值：0 成功，非 0 失败。
 * ================================================================== */

int service_uart_init(void);
int service_uart_send_byte(uint8_t byte);
int service_uart_send_buffer(const uint8_t *data, uint32_t length);
int service_uart_send_string(const char *text);
uint32_t service_uart_available(void);
uint8_t service_uart_char_available(void);
int service_uart_get_char(uint8_t *byte);
uint32_t service_uart_read(uint8_t *buffer, uint32_t length);

#endif /* SERVICE_UART_H */
