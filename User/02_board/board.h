#ifndef BOARD_H
#define BOARD_H

#include "hal_gpio.h"
#include "hal_uart.h"
#include "hal_timer.h"

/* ============================ 板级引脚映射（ESP32 DevKit） ============================
 *
 * 以 ESP32-WROOM-32 DevKitC 为例；换板时优先改本文件和 port_config.h。
 * ESP32 没有 GPIOA/GPIOB 分组，统一用 HAL_GPIO_PORT_DIRECT，
 * pin 字段直接写芯片的 GPIO 编号。
 * ==================================================================================== */

/* 板载 LED：多数 DevKit 接 GPIO2，高电平点亮 */
#define BOARD_LED1_PORT          HAL_GPIO_PORT_DIRECT
#define BOARD_LED1_PIN           2U
#define BOARD_LED1_ACTIVE_LEVEL  HAL_GPIO_LEVEL_HIGH

/* BOOT 按键：GPIO0，低电平按下 */
#define BOARD_KEY1_PORT          HAL_GPIO_PORT_DIRECT
#define BOARD_KEY1_PIN           0U
#define BOARD_KEY1_ACTIVE_LEVEL  HAL_GPIO_LEVEL_LOW

/* 增量式编码器 -> PCNT0
 * A/B/Z 选 25/26/27（支持内部上下拉）；GPIO34~39 是纯输入且没有内部上下拉。
 * 编码器若为 5V 输出，必须做电平转换或分压到 3.3V。 */
#define BOARD_ENCODER_A_PORT         HAL_GPIO_PORT_DIRECT
#define BOARD_ENCODER_A_PIN          25U
#define BOARD_ENCODER_B_PORT         HAL_GPIO_PORT_DIRECT
#define BOARD_ENCODER_B_PIN          26U
#define BOARD_ENCODER_Z_PORT         HAL_GPIO_PORT_DIRECT
#define BOARD_ENCODER_Z_PIN          27U
#define BOARD_ENCODER_Z_ACTIVE_LEVEL HAL_GPIO_LEVEL_LOW

/* 控制台串口：UART0，DevKit 上固定接 USB 转串口芯片（GPIO1/GPIO3） */
#define BOARD_UART_CONSOLE_ID       HAL_UART_0
#define BOARD_UART_CONSOLE_TX_PORT  HAL_GPIO_PORT_DIRECT
#define BOARD_UART_CONSOLE_TX_PIN   1U
#define BOARD_UART_CONSOLE_RX_PORT  HAL_GPIO_PORT_DIRECT
#define BOARD_UART_CONSOLE_RX_PIN   3U

/* 通用定时器：ESP32 用 esp_timer，clock_hz 仅保留接口兼容 */
#define BOARD_TIMER_DEFAULT_ID      HAL_TIMER_2
#define BOARD_TIMER_CLOCK_HZ        1000000UL

#endif
