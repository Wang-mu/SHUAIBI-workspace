#include "led.h"
#include <stddef.h>

static led_t s_led_default;

led_t *led_get_default(void)
{
    return &s_led_default;
}

static hal_status_t led_write(led_t *self, uint8_t on)
{
    hal_gpio_level_t level;

    if (self == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    level = on ? self->active_level
               : (self->active_level == HAL_GPIO_LEVEL_HIGH
                      ? HAL_GPIO_LEVEL_LOW
                      : HAL_GPIO_LEVEL_HIGH);

    return hal_gpio_write(&self->gpio, level);
}

hal_status_t led_init(led_t *self, const hal_gpio_config_t *config)
{
    hal_status_t status;

    if (self == NULL || config == NULL ||
        (config->active_level != HAL_GPIO_LEVEL_LOW &&
         config->active_level != HAL_GPIO_LEVEL_HIGH))
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    self->gpio = config->gpio;
    self->active_level = config->active_level;

    status = hal_gpio_init(&self->gpio, HAL_GPIO_MODE_OUTPUT_PP);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    return led_off(self);
}

hal_status_t led_on(led_t *self)
{
    return led_write(self, 1U);
}

hal_status_t led_off(led_t *self)
{
    return led_write(self, 0U);
}

hal_status_t led_toggle(led_t *self)
{
    if (self == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    return hal_gpio_toggle(&self->gpio);
}
