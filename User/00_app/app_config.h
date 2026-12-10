#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* ============================ 应用配置（所有芯片共用） ============================
 *
 * 本文件只放应用层自己的参数。芯片/板级差异请放到：
 *   User/02_board/port_config.h   （编译参数、功能开关）
 *   User/02_board/board.h         （引脚、有效电平）
 *
 * 板级配置会先被包含；这里用 #ifndef，只提供默认值，板级文件可覆盖。
 * ============================================================================== */

#include "port_config.h"

#ifndef APP_UART_BAUDRATE
#define APP_UART_BAUDRATE           115200U
#endif

#ifndef APP_UART_IRQ_PREEMPTION
#define APP_UART_IRQ_PREEMPTION     1U
#endif

#ifndef APP_UART_IRQ_SUB
#define APP_UART_IRQ_SUB            1U
#endif

/* 外部 AT WiFi 模块（例如 STM32 + ESP8266）：默认关闭。 */
#ifndef APP_WIFI_ENABLE
#define APP_WIFI_ENABLE             0U
#endif

#ifndef APP_WIFI_BAUDRATE
#define APP_WIFI_BAUDRATE           115200U
#endif

#ifndef APP_WIFI_IRQ_PREEMPTION
#define APP_WIFI_IRQ_PREEMPTION     2U
#endif

#ifndef APP_WIFI_IRQ_SUB
#define APP_WIFI_IRQ_SUB            0U
#endif

#ifndef APP_WIFI_COMMAND_TIMEOUT_MS
#define APP_WIFI_COMMAND_TIMEOUT_MS 1000U
#endif

/* 芯片原生 WiFi（例如 ESP32 STA）：默认关闭。 */
#ifndef APP_WIFI_NATIVE_ENABLE
#define APP_WIFI_NATIVE_ENABLE      0U
#endif

#ifndef APP_WIFI_NATIVE_SSID
#define APP_WIFI_NATIVE_SSID        "your-ssid"
#endif

#ifndef APP_WIFI_NATIVE_PASSWORD
#define APP_WIFI_NATIVE_PASSWORD    "your-password"
#endif

#ifndef APP_ENCODER_ENABLE
#define APP_ENCODER_ENABLE              1U
#endif

#ifndef APP_ENCODER_PPR
#define APP_ENCODER_PPR                 100U
#endif

#ifndef APP_ENCODER_REPORT_PERIOD_MS
#define APP_ENCODER_REPORT_PERIOD_MS    500U
#endif

#ifndef APP_ENCODER_IRQ_PREEMPTION
#define APP_ENCODER_IRQ_PREEMPTION      2U
#endif

#ifndef APP_ENCODER_IRQ_SUB
#define APP_ENCODER_IRQ_SUB             2U
#endif

#ifndef APP_KEY_ENABLE
#define APP_KEY_ENABLE                  1U
#endif

#ifndef APP_KEY_DEBOUNCE_MS
#define APP_KEY_DEBOUNCE_MS             20U
#endif

#ifndef APP_HEARTBEAT_PERIOD_MS
#define APP_HEARTBEAT_PERIOD_MS         1000U
#endif

/* OSAL 任务栈单位由 OS/平台适配层决定：ESP-IDF 为字节，FreeRTOS 传统实现为字。 */
#ifndef APP_TASK_STACK_SIZE
#define APP_TASK_STACK_SIZE             256U
#endif

#endif
