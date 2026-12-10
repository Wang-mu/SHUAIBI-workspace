#ifndef HAL_GPIO_H
#define HAL_GPIO_H

#include <stdint.h>
#include "hal_types.h"

/* 逻辑端口号，HAL 实现负责映射到具体芯片的 GPIOx。 */
typedef enum
{
    HAL_GPIO_PORT_A = 0,
    HAL_GPIO_PORT_B,
    HAL_GPIO_PORT_C,
    HAL_GPIO_PORT_D,
    HAL_GPIO_PORT_E,
    HAL_GPIO_PORT_F,
    HAL_GPIO_PORT_G,

    /* 非分组芯片（ESP32 等）：pin 字段直接就是芯片全局 GPIO 编号。
     * 这样新增芯片后端不需要改动驱动层和 App 层。 */
    HAL_GPIO_PORT_DIRECT = 0x7FU
} hal_gpio_port_t;

/* 当前项目实际使用的模式，新增设备时按需扩展。 */
typedef enum
{
    HAL_GPIO_MODE_OUTPUT_PP = 0,
    HAL_GPIO_MODE_AF_PP,
    HAL_GPIO_MODE_INPUT_PULL_UP,
    HAL_GPIO_MODE_INPUT_PULL_DOWN
} hal_gpio_mode_t;

typedef enum
{
    HAL_GPIO_LEVEL_LOW = 0,
    HAL_GPIO_LEVEL_HIGH
} hal_gpio_level_t;

typedef struct
{
    hal_gpio_port_t port;
    uint8_t pin;
} hal_gpio_t;

/* 通用 GPIO 设备描述：设备树定义，驱动/服务层按此消费（芯片无关） */
typedef struct
{
    hal_gpio_t gpio;
    hal_gpio_level_t active_level;
} hal_gpio_config_t;

hal_status_t hal_gpio_init(const hal_gpio_t *gpio, hal_gpio_mode_t mode);
hal_status_t hal_gpio_read(const hal_gpio_t *gpio, hal_gpio_level_t *level);
hal_status_t hal_gpio_write(const hal_gpio_t *gpio, hal_gpio_level_t level);
hal_status_t hal_gpio_toggle(const hal_gpio_t *gpio);

#endif
