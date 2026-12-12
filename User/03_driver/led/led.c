#include "led.h"

#include <stddef.h>

/**
 * @brief 初始化 LED 对应的 GPIO 为推挽输出。
 * @param led LED 设备指针。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 * @throws 无
 */
hal_status_t led_init(led_t *led)
{
    if (led == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    return hal_gpio_init(&led->gpio.gpio, HAL_GPIO_MODE_OUTPUT_PP);
}

/**
 * @brief 点亮 LED：输出配置的有效电平。
 * @param led LED 设备指针。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 * @throws 无
 */
hal_status_t led_on(led_t *led)
{
    if (led == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    return hal_gpio_write(&led->gpio.gpio, led->gpio.active_level);
}

/**
 * @brief 熄灭 LED：输出有效电平的反相。
 * @param led LED 设备指针。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 * @throws 无
 */
hal_status_t led_off(led_t *led)
{
    if (led == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    hal_gpio_level_t off_level = (led->gpio.active_level == HAL_GPIO_LEVEL_HIGH)
                                     ? HAL_GPIO_LEVEL_LOW
                                     : HAL_GPIO_LEVEL_HIGH;
    return hal_gpio_write(&led->gpio.gpio, off_level);
}

/**
 * @brief 翻转 LED 电平状态（不依赖当前状态记录）。
 * @param led LED 设备指针。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 * @throws 无
 */
hal_status_t led_toggle(led_t *led)
{
    if (led == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    return hal_gpio_toggle(&led->gpio.gpio);
}
