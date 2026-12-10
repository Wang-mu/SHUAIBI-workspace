#include "key.h"
#include <stddef.h>

static key_t s_key_default;

key_t *key_get_default(void)
{
    return &s_key_default;
}

hal_status_t key_init(key_t *self, const key_config_t *config)
{
    hal_gpio_level_t level;
    hal_gpio_mode_t mode;
    hal_status_t status;

    if (self == NULL || config == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    if (config->gpio.active_level != HAL_GPIO_LEVEL_LOW &&
        config->gpio.active_level != HAL_GPIO_LEVEL_HIGH)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    self->gpio         = config->gpio.gpio;
    self->active_level = config->gpio.active_level;
    self->debounce_ms  = config->debounce_ms;
    self->pending_event = KEY_EVENT_NONE;

    /* 低有效按键按到 GND，用上拉；高有效按键按到 3.3V，用下拉 */
    mode = (self->active_level == HAL_GPIO_LEVEL_HIGH)
               ? HAL_GPIO_MODE_INPUT_PULL_DOWN
               : HAL_GPIO_MODE_INPUT_PULL_UP;

    status = hal_gpio_init(&self->gpio, mode);
    if (status != HAL_STATUS_OK)
    {
        self->initialized = 0U;
        return status;
    }

    /* 以初始化瞬间的电平作为稳定状态，避免上电误报一次事件 */
    status = hal_gpio_read(&self->gpio, &level);
    if (status != HAL_STATUS_OK)
    {
        self->initialized = 0U;
        return status;
    }

    self->last_sample    = (level == self->active_level) ? 1U : 0U;
    self->stable_pressed = self->last_sample;
    self->last_change_ms = 0U;
    self->initialized    = 1U;

    return HAL_STATUS_OK;
}

void key_process(key_t *self, uint32_t now_ms)
{
    hal_gpio_level_t level;
    uint8_t pressed;

    if (self == NULL || self->initialized == 0U)
    {
        return;
    }

    if (hal_gpio_read(&self->gpio, &level) != HAL_STATUS_OK)
    {
        return;
    }

    pressed = (level == self->active_level) ? 1U : 0U;

    if (pressed != self->last_sample)
    {
        self->last_sample    = pressed;
        self->last_change_ms = now_ms;
        return;
    }

    if (pressed != self->stable_pressed &&
        (uint32_t)(now_ms - self->last_change_ms) >= self->debounce_ms)
    {
        self->stable_pressed = pressed;
        self->pending_event  = (pressed != 0U) ? KEY_EVENT_PRESSED : KEY_EVENT_RELEASED;
    }
}

key_event_t key_take_event(key_t *self)
{
    key_event_t event;

    if (self == NULL)
    {
        return KEY_EVENT_NONE;
    }

    event = (key_event_t)self->pending_event;
    self->pending_event = KEY_EVENT_NONE;
    return event;
}

uint8_t key_is_pressed(const key_t *self)
{
    if (self == NULL)
    {
        return 0U;
    }

    return self->stable_pressed;
}
