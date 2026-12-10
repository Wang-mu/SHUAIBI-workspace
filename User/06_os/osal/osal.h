#ifndef OSAL_H
#define OSAL_H

#include <stdint.h>
#include "osal_config.h"

/* ============================ OSAL 最小接口 ============================
 *
 * 上层只使用这些能力，不直接 include FreeRTOS.h。
 * 当前裸机路径可用；HAL_USE_RTOS=1 时自动切换到 FreeRTOS 实现。
 * 不包装 FreeRTOS 的全部 API，只覆盖项目实际需要的能力。
 * ==================================================================== */

typedef enum
{
    OSAL_OK = 0,
    OSAL_ERROR,
    OSAL_TIMEOUT,
    OSAL_UNSUPPORTED
} osal_status_t;

void        osal_init(void);
uint32_t    osal_get_tick_ms(void);
void        osal_delay_ms(uint32_t ms);

void        osal_critical_enter(void);
void        osal_critical_exit(void);

osal_status_t osal_mutex_create(void **mutex);
osal_status_t osal_mutex_lock(void *mutex, uint32_t timeout_ms);
osal_status_t osal_mutex_unlock(void *mutex);

osal_status_t osal_task_create(void **task,
                               const char *name,
                               void (*entry)(void *),
                               void *arg,
                               uint32_t stack_words,
                               uint32_t priority);
void        osal_start_scheduler(void);

#endif
