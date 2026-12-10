#include "hal_timer.h"
#include "esp_timer.h"
#include <stddef.h>

/* ESP32 定时器后端：用 esp_timer 的周期模式，回调在 esp_timer 任务上下文执行，
 * 不属于中断上下文，因此上层回调里可以调用 FreeRTOS 接口。
 * clock_hz / preemption_priority / sub_priority 在 ESP32 上没有对应概念，忽略。
 */

#define HAL_TIMER_SLOT_COUNT 2U

typedef struct
{
    esp_timer_handle_t handle;
    uint64_t period_us;
} hal_timer_slot_t;

static hal_timer_slot_t s_timer_slots[HAL_TIMER_SLOT_COUNT];

static void hal_timer_esp_callback(void *argument)
{
    hal_timer_t *self = (hal_timer_t *)argument;

    if (self != NULL && self->callback != NULL)
    {
        self->callback(self->context);
    }
}

hal_status_t hal_timer_init(hal_timer_t *self, const hal_timer_config_t *config)
{
    esp_timer_create_args_t args = { 0 };
    hal_timer_slot_t *slot;

    if (self == NULL || config == NULL || config->period_ms == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    if ((unsigned int)config->id >= HAL_TIMER_SLOT_COUNT)
    {
        return HAL_STATUS_UNSUPPORTED;
    }

    slot = &s_timer_slots[config->id];

    if (slot->handle != NULL)
    {
        (void)esp_timer_stop(slot->handle);
        (void)esp_timer_delete(slot->handle);
        slot->handle = NULL;
    }

    args.callback      = hal_timer_esp_callback;
    args.arg           = self;
    args.dispatch_method = ESP_TIMER_TASK;
    args.name          = "hal_timer";

    if (esp_timer_create(&args, &slot->handle) != ESP_OK)
    {
        return HAL_STATUS_ERROR;
    }

    slot->period_us = (uint64_t)config->period_ms * 1000ULL;

    self->id          = config->id;
    self->initialized = 1U;
    return HAL_STATUS_OK;
}

hal_status_t hal_timer_start(hal_timer_t *self)
{
    hal_timer_slot_t *slot;

    if (self == NULL || self->initialized == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    if ((unsigned int)self->id >= HAL_TIMER_SLOT_COUNT)
    {
        return HAL_STATUS_UNSUPPORTED;
    }

    slot = &s_timer_slots[self->id];
    if (slot->handle == NULL || slot->period_us == 0U)
    {
        return HAL_STATUS_ERROR;
    }

    return (esp_timer_start_periodic(slot->handle, slot->period_us) == ESP_OK)
               ? HAL_STATUS_OK
               : HAL_STATUS_ERROR;
}

hal_status_t hal_timer_set_callback(hal_timer_t *self,
                                    hal_timer_callback_t callback,
                                    void *context)
{
    if (self == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    self->callback = callback;
    self->context  = context;
    return HAL_STATUS_OK;
}
