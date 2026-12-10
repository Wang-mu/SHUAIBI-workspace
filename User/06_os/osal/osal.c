#include "osal.h"
#include <stddef.h>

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
#include "sys_init.h"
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
    vTaskDelay(pdMS_TO_TICKS(ms));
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
                               void (*entry)(void *),
                               void *arg,
                               uint32_t stack_words,
                               uint32_t priority)
{
    TaskHandle_t handle = NULL;
    BaseType_t result;

    if (entry == NULL)
    {
        return OSAL_ERROR;
    }

    result = xTaskCreate((TaskFunction_t)entry,
                         name,
                         (configSTACK_DEPTH_TYPE)stack_words,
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

void osal_start_scheduler(void)
{
#if defined(ESP_PLATFORM)
    /* ESP-IDF 启动时调度器已经在运行，app_main 本身就是一个任务。 */
#else
    vTaskStartScheduler();
#endif
}

#else

uint32_t osal_get_tick_ms(void)
{
    return sys_get_tick();
}

void osal_delay_ms(uint32_t ms)
{
    sys_delay_ms(ms);
}

void osal_critical_enter(void)
{
    sys_critical_enter();
}

void osal_critical_exit(void)
{
    sys_critical_exit();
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
                               void (*entry)(void *),
                               void *arg,
                               uint32_t stack_words,
                               uint32_t priority)
{
    (void)task;
    (void)name;
    (void)entry;
    (void)arg;
    (void)stack_words;
    (void)priority;
    return OSAL_UNSUPPORTED;
}

void osal_start_scheduler(void)
{
}

#endif
