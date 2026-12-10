#ifndef HAL_TIMER_H
#define HAL_TIMER_H

#include <stdint.h>
#include "hal_types.h"

/* ========================== HAL TIMER 接口（芯片无关） ==========================
 *
 * 位置：04_hal/hal_api/ = 芯片无关接口层，不包含任何具体芯片头文件。
 * 实现：04_hal/impl_<chip>/hal_timer.c。
 *       当前 ESP32 实现把 hal_timer_id_t 落到 esp_timer。
 *
 * 职责：通用定时器 + 周期回调。上层只说“要第几个定时器、周期多少毫秒”，
 *       不需要知道它对应哪颗芯片的哪个硬件定时器、要开哪个时钟、挂哪个中断。
 * 配置对象由调用方持有，HAL 不保存固定硬件定时器策略。
 * 换芯片时本头保持稳定，替换 04_hal/impl_<chip>/ 下的实现即可。
 *
 * 调用链：03_driver/timer → HAL_TIMER → 芯片厂商 SDK
 * ============================================================================ */

/* 逻辑定时器编号：映射到哪颗芯片的哪个硬件，由实现决定 */
typedef enum
{
    HAL_TIMER_1 = 0,
    HAL_TIMER_2
} hal_timer_id_t;

typedef void (*hal_timer_callback_t)(void *context);

typedef struct
{
    hal_timer_id_t id;
    uint16_t period_ms;
    uint32_t clock_hz;
    uint8_t preemption_priority;
    uint8_t sub_priority;
} hal_timer_config_t;

typedef struct
{
    hal_timer_id_t id;
    hal_timer_callback_t callback;
    void *context;
    uint8_t initialized;
} hal_timer_t;

hal_status_t hal_timer_init(hal_timer_t *self, const hal_timer_config_t *config);
hal_status_t hal_timer_start(hal_timer_t *self);
hal_status_t hal_timer_set_callback(hal_timer_t *self,
                                    hal_timer_callback_t callback,
                                    void *context);

#endif /* HAL_TIMER_H */
