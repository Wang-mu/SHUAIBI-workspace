#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* ============================ 应用 / 板级配置 ============================
 *
 * 所有配置集中在本文件：应用参数与板子相关参数都在这里，改一处即可。
 * 芯片底层适配放在 User/04_hal/impl_*，OS 适配放在 User/06_os/。
 *
 * 新增外设驱动时，引脚映射（哪个 GPIO 接 LED/按键等）也加到本文件，
 * 需要时 include 对应的 hal_api 头文件取 HAL_GPIO_PORT_DIRECT 等常量。
 * ====================================================================== */

/* 心跳周期（毫秒）：骨架任务打印间隔。 */
#ifndef APP_HEARTBEAT_PERIOD_MS
#define APP_HEARTBEAT_PERIOD_MS         1000U
#endif

/* OSAL 任务栈大小：ESP-IDF 单位为字节，传统 FreeRTOS 为字。 */
#ifndef APP_TASK_STACK_SIZE
#define APP_TASK_STACK_SIZE             4096U
#endif

/* ============================ 板级引脚映射 ============================
 * 引脚宏在此集中定义。HAL_GPIO_PORT_DIRECT 等常量来自 hal_gpio.h，
 * app.c 里已包含，无需在此重复 include。
 * ====================================================================== */

/* 板载 LED：ESP32-S3 DevKit 常见为 GPIO48，高电平点亮。
 * 若灯不亮，改 BOARD_LED1_PIN 为你的板子实际引脚（如 2、8）再重新编译烧录。 */
#define BOARD_LED1_PORT          HAL_GPIO_PORT_DIRECT
#define BOARD_LED1_PIN           48U
#define BOARD_LED1_ACTIVE_LEVEL  HAL_GPIO_LEVEL_HIGH

/* LED 闪烁半周期（亮/灭各持续多久，毫秒）。 */
#ifndef APP_LED_BLINK_MS
#define APP_LED_BLINK_MS        500U
#endif

#endif
