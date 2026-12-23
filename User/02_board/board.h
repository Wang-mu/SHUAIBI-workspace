#ifndef BOARD_H
#define BOARD_H

/* ============================ 板级资源映射 ============================
 *
 * 只描述“板子把某个外设接到了哪个芯片资源”，不包含驱动行为。
 * 新增外设时在这里补端口、引脚和有效电平。
 * ============================================================================== */

#include "hal_gpio.h"
#include "hal_spi.h"
#include "hal_timer.h"
#include "hal_uart.h"

/* 板载 LED：ESP32-S3 DevKit 常见为 GPIO48，高电平点亮。 */
#define BOARD_LED1_PORT          HAL_GPIO_PORT_DIRECT
#define BOARD_LED1_PIN           48U
#define BOARD_LED1_ACTIVE_LEVEL  HAL_GPIO_LEVEL_HIGH

/* ============================ SPI LCD 模组 ============================
 * 2.4 寸 SPI LCD（常见为 ST7789V / ILI9341 控制器，240x320 RGB565）。
 * 接线：
 *   SCK  -> GPIO7    MOSI/SDI -> GPIO6    MISO/SDO -> GPIO5（可选）
 *   CS   -> GPIO3    DC       -> GPIO4    RESET    -> GPIO2
 *   LED/VCC -> 3V3   GND -> GND；触摸 T_DIN/T_CS/T_CLK 未使用。
 *
 * 注意：GPIO3 是 ESP32-S3 的 strapping 引脚，GPIO2 也常参与上电默认配置。
 * 请确认模组上 CS/RESET 的上电默认电平不会把芯片带入错误启动模式；
 * 若出现启动异常，可改用其他空闲 GPIO。
 * ====================================================================== */

#define BOARD_LCD_CONTROLLER_AUTO       0U
#define BOARD_LCD_CONTROLLER_ST7789V    1U
#define BOARD_LCD_CONTROLLER_ILI9341    2U
#define BOARD_LCD_CONTROLLER_CUSTOM     3U

/* 当前模组已确认使用 ILI9341；如需自动识别可改为 BOARD_LCD_CONTROLLER_AUTO。 */
#ifndef BOARD_LCD_CONTROLLER
#define BOARD_LCD_CONTROLLER            BOARD_LCD_CONTROLLER_ILI9341
#endif

/* AUTO 模式下读不到 ID 或 ID 未识别时使用的内置控制器。 */
#ifndef BOARD_LCD_AUTO_FALLBACK
#define BOARD_LCD_AUTO_FALLBACK         BOARD_LCD_CONTROLLER_ILI9341
#endif

/* CUSTOM 控制器：在板级代码中定义 lcd_init_command_t 初始化表后覆盖以下宏。
 * AUTO + CUSTOM 回退时同样使用这张表。 */
#ifndef BOARD_LCD_CUSTOM_INIT
#define BOARD_LCD_CUSTOM_INIT           0
#endif
#ifndef BOARD_LCD_CUSTOM_INIT_COUNT
#define BOARD_LCD_CUSTOM_INIT_COUNT     0U
#endif

#define BOARD_LCD_SPI_PORT              HAL_SPI_2
#define BOARD_LCD_SPI_SCK_PORT          HAL_GPIO_PORT_DIRECT
#define BOARD_LCD_SPI_SCK_PIN           7U
#define BOARD_LCD_SPI_MOSI_PORT         HAL_GPIO_PORT_DIRECT
#define BOARD_LCD_SPI_MOSI_PIN          6U
#define BOARD_LCD_SPI_MISO_PORT         HAL_GPIO_PORT_DIRECT
#define BOARD_LCD_SPI_MISO_PIN          5U
#define BOARD_LCD_SPI_MISO_ENABLED      1U
#define BOARD_LCD_SPI_CLOCK_HZ          10000000U
#define BOARD_LCD_SPI_MAX_TRANSFER      512U

#define BOARD_LCD_CS_PORT               HAL_GPIO_PORT_DIRECT
#define BOARD_LCD_CS_PIN                3U
#define BOARD_LCD_CS_ACTIVE_LEVEL       HAL_GPIO_LEVEL_LOW

#define BOARD_LCD_DC_PORT               HAL_GPIO_PORT_DIRECT
#define BOARD_LCD_DC_PIN                4U

#define BOARD_LCD_RESET_PORT            HAL_GPIO_PORT_DIRECT
#define BOARD_LCD_RESET_PIN             2U
#define BOARD_LCD_RESET_ACTIVE_LEVEL    HAL_GPIO_LEVEL_LOW

#define BOARD_LCD_WIDTH                 320U
#define BOARD_LCD_HEIGHT                240U
#define BOARD_LCD_X_OFFSET              0U
#define BOARD_LCD_Y_OFFSET              0U

/* 不同批次模组颜色反相/方向可能不同，可按实际显示效果调整。
 * 换尺寸或旋转屏幕时，同时修改 WIDTH/HEIGHT、X/Y_OFFSET 与 MADCTL：
 * MADCTL 的 MV 位交换横竖方向，MX/MY 镜像，BGR 位交换红蓝顺序。
 * ILI9341 当前使用 0x28（MV|BGR）横屏 320x240 显示；ST7789V 常见为 0x00。 */
#ifndef BOARD_LCD_INVERT_COLORS
#if BOARD_LCD_CONTROLLER == BOARD_LCD_CONTROLLER_ILI9341
#define BOARD_LCD_INVERT_COLORS         0U
#else
#define BOARD_LCD_INVERT_COLORS         1U
#endif
#endif

#ifndef BOARD_LCD_MADCTL
#if BOARD_LCD_CONTROLLER == BOARD_LCD_CONTROLLER_ILI9341
#define BOARD_LCD_MADCTL                0x28U
#else
#define BOARD_LCD_MADCTL                0x00U
#endif
#endif

/* ============================ 硬件定时器 ============================
 * ESP-IDF 下 1ms 系统时基由 FreeRTOS tick 提供（CONFIG_FREERTOS_HZ=1000），
 * 不再占用硬件定时器产生 tick。HAL_TIMER_1/2 留给需要独立周期或 us 级
 * 确定性的外设（触发 ADC、PWM 同步等），由对应驱动按需使用。
 * ==================================================================== */

/* ============================ 应用业务串口 ============================
 * 默认使用 UART1：TX=GPIO17，RX=GPIO18，115200 8N1。
 * 接线（模块与开发板交叉）：
 *   USB-TTL TXD -> GPIO18    USB-TTL RXD -> GPIO17    GND -> GND
 * UART0（GPIO43/44）保留给日志和下载控制台，不要与业务串口混用。
 * 实际接线不同时只需修改下面的引脚宏。
 * ====================================================================== */

#ifndef BOARD_UART_APP_ID
#define BOARD_UART_APP_ID               HAL_UART_1
#endif
#ifndef BOARD_UART_APP_TX_PORT
#define BOARD_UART_APP_TX_PORT          HAL_GPIO_PORT_DIRECT
#endif
#ifndef BOARD_UART_APP_TX_PIN
#define BOARD_UART_APP_TX_PIN           17U
#endif
#ifndef BOARD_UART_APP_RX_PORT
#define BOARD_UART_APP_RX_PORT          HAL_GPIO_PORT_DIRECT
#endif
#ifndef BOARD_UART_APP_RX_PIN
#define BOARD_UART_APP_RX_PIN           18U
#endif
#ifndef BOARD_UART_APP_BAUDRATE
#define BOARD_UART_APP_BAUDRATE         115200U
#endif

#endif
