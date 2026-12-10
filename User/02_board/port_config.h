#ifndef PORT_CONFIG_H
#define PORT_CONFIG_H

/* ============================ ESP32 板级配置 ============================
 * 只放“这棵芯片/这块板子”的编译配置。
 * 应用层参数在 User/00_app/app_config.h 中提供默认值，可在这里覆盖。
 *
 * ESP-IDF 的 stdout 已经由系统连接好，不需要 fputc 重定向。
 * ESP-IDF 的任务栈参数单位是字节。
 * ====================================================================== */

#define PORT_LOG_UART_REDIRECT  0U
#define APP_TASK_STACK_SIZE     4096U

/* ESP32 使用芯片原生 WiFi，不使用外部 AT 模块。 */
#define APP_WIFI_ENABLE         0U
#define APP_WIFI_NATIVE_ENABLE  0U

#endif
