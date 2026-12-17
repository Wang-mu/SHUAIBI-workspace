#ifndef OSAL_H
#define OSAL_H

#include <stdint.h>
#include "osal_config.h"

/* ============================ OSAL 最小接口 ============================
 *
 * 上层只使用这些能力，不直接 include FreeRTOS.h。
 * “有没有系统”只在 osal.c 内部处理，应用层只写一份代码。
 * 不包装 FreeRTOS 的全部 API，只覆盖项目实际需要的能力。
 * ==================================================================== */

typedef enum
{
    OSAL_OK = 0,
    OSAL_ERROR,
    OSAL_TIMEOUT,
    OSAL_UNSUPPORTED
} osal_status_t;

typedef void (*osal_entry_t)(void *arg);

void        osal_init(void);
uint32_t    osal_get_tick_ms(void);
void        osal_delay_ms(uint32_t ms);

void        osal_critical_enter(void);
void        osal_critical_exit(void);

osal_status_t osal_mutex_create(void **mutex);
osal_status_t osal_mutex_lock(void *mutex, uint32_t timeout_ms);
osal_status_t osal_mutex_unlock(void *mutex);

/* RTOS 专用：裸机下返回 OSAL_UNSUPPORTED。
 * stack_bytes 统一按字节传入，由实现换算成目标系统的栈单位。 */
osal_status_t osal_task_create(void **task,
                               const char *name,
                               osal_entry_t entry,
                               void *arg,
                               uint32_t stack_bytes,
                               uint32_t priority);

/* 启动应用：有系统就创建主任务并启动调度器，裸机就直接运行 entry。
 * entry 不应返回。ESP-IDF 的调度器在 app_main 之前已运行，本函数返回后
 * app_main 可以正常结束。 */
void        osal_run(osal_entry_t entry,
                     void *arg,
                     uint32_t stack_bytes,
                     uint32_t priority);

void        osal_start_scheduler(void);

#endif
