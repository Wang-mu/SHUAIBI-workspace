#include "hal_gpio.h"
#include "driver/gpio.h"
#include <stddef.h>

/* ESP32 GPIO 后端：
 * - HAL_GPIO_PORT_DIRECT：pin 就是全局 GPIO 编号（推荐新板使用）
 * - HAL_GPIO_PORT_A..G：兼容旧 board.h，按 port*16 + pin 映射
 */
static hal_status_t hal_gpio_resolve(const hal_gpio_t *gpio, gpio_num_t *num)
{
    int gpio_num;

    if (gpio == NULL || num == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    if (gpio->port == HAL_GPIO_PORT_DIRECT)
    {
        gpio_num = (int)gpio->pin;
    }
    else if ((unsigned int)gpio->port <= (unsigned int)HAL_GPIO_PORT_G)
    {
        if (gpio->pin > 15U)
        {
            return HAL_STATUS_INVALID_ARGUMENT;
        }
        gpio_num = (int)gpio->port * 16 + (int)gpio->pin;
    }
    else
    {
        return HAL_STATUS_UNSUPPORTED;
    }

    if (gpio_num < 0 || !GPIO_IS_VALID_GPIO(gpio_num))
    {
        return HAL_STATUS_UNSUPPORTED;
    }

    *num = (gpio_num_t)gpio_num;
    return HAL_STATUS_OK;
}

hal_status_t hal_gpio_init(const hal_gpio_t *gpio, hal_gpio_mode_t mode)
{
    gpio_config_t config = { 0 };
    gpio_num_t num;
    hal_status_t status = hal_gpio_resolve(gpio, &num);

    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    config.pin_bit_mask = 1ULL << (unsigned int)num;
    config.intr_type    = GPIO_INTR_DISABLE;

    switch (mode)
    {
        case HAL_GPIO_MODE_OUTPUT_PP:
            /* 输入也打开，hal_gpio_toggle 才能读回当前电平 */
            config.mode = GPIO_MODE_INPUT_OUTPUT;
            break;
        case HAL_GPIO_MODE_INPUT_PULL_UP:
            config.mode        = GPIO_MODE_INPUT;
            config.pull_up_en  = GPIO_PULLUP_ENABLE;
            break;
        case HAL_GPIO_MODE_INPUT_PULL_DOWN:
            config.mode         = GPIO_MODE_INPUT;
            config.pull_down_en = GPIO_PULLDOWN_ENABLE;
            break;
        case HAL_GPIO_MODE_AF_PP:
            /* ESP32 用 GPIO Matrix 把外设信号路由到引脚，没有 AF 复用概念 */
            return HAL_STATUS_UNSUPPORTED;
        default:
            return HAL_STATUS_UNSUPPORTED;
    }

    return (gpio_config(&config) == ESP_OK) ? HAL_STATUS_OK : HAL_STATUS_ERROR;
}

hal_status_t hal_gpio_read(const hal_gpio_t *gpio, hal_gpio_level_t *level)
{
    gpio_num_t num;
    hal_status_t status;

    if (level == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    status = hal_gpio_resolve(gpio, &num);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    *level = gpio_get_level(num) ? HAL_GPIO_LEVEL_HIGH : HAL_GPIO_LEVEL_LOW;
    return HAL_STATUS_OK;
}

hal_status_t hal_gpio_write(const hal_gpio_t *gpio, hal_gpio_level_t level)
{
    gpio_num_t num;
    hal_status_t status;

    if (level != HAL_GPIO_LEVEL_LOW && level != HAL_GPIO_LEVEL_HIGH)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    status = hal_gpio_resolve(gpio, &num);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    return (gpio_set_level(num, (uint32_t)(level == HAL_GPIO_LEVEL_HIGH)) == ESP_OK)
               ? HAL_STATUS_OK
               : HAL_STATUS_ERROR;
}

hal_status_t hal_gpio_toggle(const hal_gpio_t *gpio)
{
    gpio_num_t num;
    hal_status_t status = hal_gpio_resolve(gpio, &num);

    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    return (gpio_set_level(num, (uint32_t)!gpio_get_level(num)) == ESP_OK)
               ? HAL_STATUS_OK
               : HAL_STATUS_ERROR;
}
