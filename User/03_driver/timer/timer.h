#ifndef DRIVER_TIMER_H
#define DRIVER_TIMER_H

#include <stdint.h>
#include "hal_types.h"
#include "hal_timer.h"

/* ========================== DRIVER TIMER 层 ==========================
 *
 * 职责：封装一个通用定时器实例及周期回调。
 * 定时器编号、周期、输入时钟和中断优先级由调用方配置。
 *
 * 调用链：APP / Service → Driver_TIMER → HAL_TIMER → STM32 标准库
 * ================================================================= */

typedef struct
{
    hal_timer_id_t id;
    uint16_t period_ms;
    uint32_t clock_hz;
    uint8_t preemption_priority;
    uint8_t sub_priority;
} timer_config_t;

typedef struct
{
    hal_timer_t hal;
} timer_t;

timer_t *timer_get_default(void);
hal_status_t timer_init(timer_t *self, const timer_config_t *config);
hal_status_t timer_start(timer_t *self);
hal_status_t timer_set_callback(timer_t *self,
                                hal_timer_callback_t callback,
                                void *context);

#endif
