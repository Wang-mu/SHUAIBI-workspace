#ifndef DRIVER_LED_H
#define DRIVER_LED_H

#include <stdint.h>
#include "hal_gpio.h"

/* ========================== DRIVER LED 层 ==========================
 *
 * 职责：封装 LED 硬件操作（GPIO 极性、初始化）。
 * 所有硬件访问通过 HAL GPIO 完成。
 *
 * 当前只有一种 GPIO 实现，因此直接定义状态和函数，不使用 ops 虚表。
 * 调用链：App / Service → Driver_LED → HAL_GPIO → STM32 标准库
 * 默认实例由本驱动持有，调用方通过 led_get_default() 使用，不在 App 里定义对象。
 * ================================================================= */

typedef struct
{
    hal_gpio_t gpio;
    hal_gpio_level_t active_level;
} led_t;

led_t  *led_get_default(void);
hal_status_t led_init(led_t *self, const hal_gpio_config_t *config);
hal_status_t led_on(led_t *self);
hal_status_t led_off(led_t *self);
hal_status_t led_toggle(led_t *self);

#endif
