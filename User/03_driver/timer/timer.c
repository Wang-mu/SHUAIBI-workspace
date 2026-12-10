#include "timer.h"
#include <stddef.h>

/* ========================== DRIVER TIMER 层 ==========================
 *
 * 只负责把配置翻译成 HAL_TIMER 配置，不绑定具体 TIMx。
 * 这样同一份驱动可以在不同板子上选择不同定时器。
 * ================================================================= */

static timer_t s_timer_default;

timer_t *timer_get_default(void)
{
    return &s_timer_default;
}

hal_status_t timer_init(timer_t *self, const timer_config_t *config)
{
    hal_timer_config_t hal_cfg;

    if (self == NULL || config == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    hal_cfg.id                  = config->id;
    hal_cfg.period_ms           = config->period_ms;
    hal_cfg.clock_hz            = config->clock_hz;
    hal_cfg.preemption_priority = config->preemption_priority;
    hal_cfg.sub_priority        = config->sub_priority;

    return hal_timer_init(&self->hal, &hal_cfg);
}

hal_status_t timer_start(timer_t *self)
{
    if (self == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    return hal_timer_start(&self->hal);
}

hal_status_t timer_set_callback(timer_t *self,
                                hal_timer_callback_t callback,
                                void *context)
{
    if (self == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    return hal_timer_set_callback(&self->hal, callback, context);
}
