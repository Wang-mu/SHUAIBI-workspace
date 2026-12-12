#ifndef LED_H
#define LED_H

#include "hal_gpio.h"

/**
 * @brief LED 设备描述符（芯片无关）。
 *
 * 由应用层提供引脚配置，驱动层只消费 HAL GPIO 接口，不直接操作寄存器。
 */
typedef struct
{
    hal_gpio_config_t gpio;   /**< GPIO 描述 + 有效电平 */
} led_t;

/**
 * @brief 初始化 LED 设备，配置为推挽输出。
 * @param led LED 设备指针，不能为 NULL。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 * @throws 无
 */
hal_status_t led_init(led_t *led);

/**
 * @brief 点亮 LED（输出有效电平）。
 * @param led LED 设备指针。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 * @throws 无
 */
hal_status_t led_on(led_t *led);

/**
 * @brief 熄灭 LED（输出无效电平）。
 * @param led LED 设备指针。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 * @throws 无
 */
hal_status_t led_off(led_t *led);

/**
 * @brief 翻转 LED 当前状态。
 * @param led LED 设备指针。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 * @throws 无
 */
hal_status_t led_toggle(led_t *led);

#endif
