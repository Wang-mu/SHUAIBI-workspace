#include "timer.h"

#include <stddef.h>

static void timer_hal_callback(void *context)
{
    timer_t *self = (timer_t *)context;

    if (self != NULL && self->callback != NULL)
    {
        self->callback(self->context);
    }
}

hal_status_t timer_init(timer_t *self, const timer_config_t *config)
{
    hal_timer_config_t hal_config = { 0 };
    hal_status_t status;

    if (self == NULL || config == NULL || config->period_ms == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    self->callback = NULL;
    self->context = NULL;
    self->hal.callback = NULL;
    self->hal.context = NULL;
    self->hal.initialized = 0U;

    hal_config.id = config->id;
    hal_config.period_ms = config->period_ms;

    status = hal_timer_init(&self->hal, &hal_config);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    status = hal_timer_set_callback(&self->hal, timer_hal_callback, self);
    if (status != HAL_STATUS_OK)
    {
        self->hal.initialized = 0U;
        return status;
    }

    return HAL_STATUS_OK;
}

hal_status_t timer_set_callback(timer_t *self,
                                timer_callback_t callback,
                                void *context)
{
    if (self == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    self->callback = callback;
    self->context = context;
    return HAL_STATUS_OK;
}

hal_status_t timer_start(timer_t *self)
{
    if (self == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    return hal_timer_start(&self->hal);
}
