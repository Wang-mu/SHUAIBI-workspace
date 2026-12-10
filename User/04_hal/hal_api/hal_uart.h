#ifndef HAL_UART_H
#define HAL_UART_H

#include <stdint.h>
#include "hal_gpio.h"
#include "hal_types.h"

/* ========================== HAL UART 接口（芯片无关） ==========================
 *
 * 位置：04_hal/hal_api/，不包含任何具体芯片头文件。
 * 实现：04_hal/impl_<chip>/hal_uart.c。
 * 引脚、串口实例和中断优先级全部由配置传入，HAL 不绑定具体板型。
 * ============================================================================ */

typedef enum
{
    HAL_UART_1 = 0,
    HAL_UART_2,

    /* UART0：多数芯片的调试/控制台口（ESP32 即 UART0，接板载 USB 转串口） */
    HAL_UART_0
} hal_uart_id_t;

typedef void (*hal_uart_rx_callback_t)(void *context, uint8_t byte);

typedef struct
{
    hal_uart_id_t id;
    hal_gpio_t tx;
    hal_gpio_t rx;
    uint32_t baudrate;
    uint8_t preemption_priority;
    uint8_t sub_priority;
} hal_uart_config_t;

typedef struct
{
    hal_uart_id_t id;
    hal_uart_rx_callback_t rx_callback;
    void *rx_context;
    uint8_t initialized;
} hal_uart_t;

hal_status_t hal_uart_init(hal_uart_t *self, const hal_uart_config_t *config);
hal_status_t hal_uart_send_byte(hal_uart_t *self, uint8_t byte);
hal_status_t hal_uart_receive_byte(hal_uart_t *self, uint8_t *byte);
hal_status_t hal_uart_set_rx_callback(hal_uart_t *self,
                                      hal_uart_rx_callback_t callback,
                                      void *context);

#endif /* HAL_UART_H */
