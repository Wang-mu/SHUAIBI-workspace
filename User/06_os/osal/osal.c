#include "osal.h"

#include <stddef.h>
#include <stdlib.h>

#if OSAL_USE_RTOS
#if defined(ESP_PLATFORM)
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#else
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#endif
#else
#include "hal_system.h"
#endif

void osal_init(void)
{
}

#if OSAL_USE_RTOS

#if defined(ESP_PLATFORM)
static portMUX_TYPE s_osal_critical_mux = portMUX_INITIALIZER_UNLOCKED;
#endif

uint32_t osal_get_tick_ms(void)
{
    return (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
}

void osal_delay_ms(uint32_t ms)
{
    if (ms != 0U)
    {
        TickType_t ticks = pdMS_TO_TICKS(ms);
        vTaskDelay(ticks == 0U ? 1U : ticks);
    }
}

void osal_critical_enter(void)
{
#if defined(ESP_PLATFORM)
    portENTER_CRITICAL(&s_osal_critical_mux);
#else
    taskENTER_CRITICAL();
#endif
}

void osal_critical_exit(void)
{
#if defined(ESP_PLATFORM)
    portEXIT_CRITICAL(&s_osal_critical_mux);
#else
    taskEXIT_CRITICAL();
#endif
}

osal_status_t osal_mutex_create(void **mutex)
{
    if (mutex == NULL)
    {
        return OSAL_ERROR;
    }

    *mutex = (void *)xSemaphoreCreateMutex();
    return (*mutex != NULL) ? OSAL_OK : OSAL_ERROR;
}

osal_status_t osal_mutex_lock(void *mutex, uint32_t timeout_ms)
{
    if (mutex == NULL)
    {
        return OSAL_ERROR;
    }

    return (xSemaphoreTake((SemaphoreHandle_t)mutex, pdMS_TO_TICKS(timeout_ms)) == pdTRUE)
               ? OSAL_OK
               : OSAL_TIMEOUT;
}

osal_status_t osal_mutex_unlock(void *mutex)
{
    if (mutex == NULL)
    {
        return OSAL_ERROR;
    }

    return (xSemaphoreGive((SemaphoreHandle_t)mutex) == pdTRUE) ? OSAL_OK : OSAL_ERROR;
}

osal_status_t osal_task_create(void **task,
                               const char *name,
                               osal_entry_t entry,
                               void *arg,
                               uint32_t stack_bytes,
                               uint32_t priority)
{
    TaskHandle_t handle = NULL;
    BaseType_t result;
    configSTACK_DEPTH_TYPE stack_depth;

    if (entry == NULL)
    {
        return OSAL_ERROR;
    }

#if defined(ESP_PLATFORM)
    /* ESP-IDF 的栈深度单位是字节。 */
    stack_depth = (configSTACK_DEPTH_TYPE)stack_bytes;
#else
    /* 原生 FreeRTOS 的栈深度单位是 StackType_t（通常是 4 字节）。 */
    stack_depth = (configSTACK_DEPTH_TYPE)(stack_bytes / sizeof(StackType_t));
#endif

    if (stack_depth == 0U)
    {
        stack_depth = 1U;
    }

    result = xTaskCreate((TaskFunction_t)entry,
                         name,
                         stack_depth,
                         arg,
                         (UBaseType_t)priority,
                         &handle);

    if (result != pdPASS)
    {
        return OSAL_ERROR;
    }

    if (task != NULL)
    {
        *task = (void *)handle;
    }

    return OSAL_OK;
}

void osal_run(osal_entry_t entry,
              void *arg,
              uint32_t stack_bytes,
              uint32_t priority)
{
    if (osal_task_create(NULL, "app", entry, arg, stack_bytes, priority) != OSAL_OK)
    {
        /* 此时任务看门狗尚未注册，交由平台故障处理。 */
        abort();
    }

#if !defined(ESP_PLATFORM)
    vTaskStartScheduler();
#endif
}

void osal_start_scheduler(void)
{
#if !defined(ESP_PLATFORM)
    /* ESP-IDF 启动时调度器已经在运行，app_main 本身就是一个任务。 */
    vTaskStartScheduler();
#endif
}

#else

uint32_t osal_get_tick_ms(void)
{
    return hal_get_tick();
}

void osal_delay_ms(uint32_t ms)
{
    uint32_t start = hal_get_tick();

    while ((uint32_t)(hal_get_tick() - start) < ms)
    {
    }
}

void osal_critical_enter(void)
{
    hal_irq_disable();
}

void osal_critical_exit(void)
{
    hal_irq_enable();
}

osal_status_t osal_mutex_create(void **mutex)
{
    if (mutex != NULL)
    {
        *mutex = NULL;
    }

    return OSAL_UNSUPPORTED;
}

osal_status_t osal_mutex_lock(void *mutex, uint32_t timeout_ms)
{
    (void)mutex;
    (void)timeout_ms;
    return OSAL_UNSUPPORTED;
}

osal_status_t osal_mutex_unlock(void *mutex)
{
    (void)mutex;
    return OSAL_UNSUPPORTED;
}

osal_status_t osal_task_create(void **task,
                               const char *name,
                               osal_entry_t entry,
                               void *arg,
                               uint32_t stack_bytes,
                               uint32_t priority)
{
    (void)task;
    (void)name;
    (void)entry;
    (void)arg;
    (void)stack_bytes;
    (void)priority;
    return OSAL_UNSUPPORTED;
}

void osal_run(osal_entry_t entry,
              void *arg,
              uint32_t stack_bytes,
              uint32_t priority)
{
    (void)stack_bytes;
    (void)priority;

    if (entry == NULL)
    {
        return;
    }

    entry(arg);

    /* entry 不应返回；与 RTOS 版保持一致的“不返回”语义。 */
    for (;;)
    {
    }
}

void osal_start_scheduler(void)
{
}

#endif
