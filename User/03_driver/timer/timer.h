#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>
#include "hal_timer.h"

/* ============================ 通用定时器驱动 ============================
 *
 * 只提供“配置周期、设置回调、启动”三项能力，不绑定具体芯片或外设用途。
 * 调用链：Service -> Timer Driver -> HAL_TIMER -> 芯片 SDK
 * 回调运行在 HAL 定时器上下文，只应做置标志、累加计数等短操作。
 * ====================================================================== */

typedef void (*timer_callback_t)(void *context);

typedef struct
{
    hal_timer_id_t id;
    uint16_t period_ms;
} timer_config_t;

typedef struct
{
    hal_timer_t hal;
    timer_callback_t callback;
    void *context;
} timer_t;

hal_status_t timer_init(timer_t *self, const timer_config_t *config);
hal_status_t timer_set_callback(timer_t *self,
                                timer_callback_t callback,
                                void *context);
hal_status_t timer_start(timer_t *self);

#endif /* TIMER_H */
