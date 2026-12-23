#include "hal_system.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include <stdbool.h>
#include <stddef.h>

/* ESP32 系统服务后端：
 * - 1ms 时基由 esp_timer 提供（FreeRTOS tick 也在运行）；
 * - 临界区走 FreeRTOS 的全局中断开关；
 * - 看门狗用 esp_task_wdt（任务看门狗），超时后触发 panic 重启。
 */

static hal_systick_hook_t s_systick_hook;

void hal_system_init(void)
{
    /* ESP-IDF 已在 app_main 前完成中断和时基初始化。 */
}

uint32_t hal_get_tick(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000ULL);
}

void hal_delay_ms(uint32_t ms)
{
    TickType_t ticks;

    if (ms == 0U)
    {
        return;
    }

    ticks = pdMS_TO_TICKS(ms);
    if (ticks == 0U)
    {
        ticks = 1U;
    }
    vTaskDelay(ticks);
}

void hal_irq_disable(void)
{
    portDISABLE_INTERRUPTS();
}

void hal_irq_enable(void)
{
    portENABLE_INTERRUPTS();
}

void hal_systick_set_hook(hal_systick_hook_t hook)
{
    s_systick_hook = hook;
}

hal_status_t hal_iwdg_init(uint32_t timeout_ms)
{
    esp_task_wdt_config_t config =
    {
        .timeout_ms     = timeout_ms,
        .idle_core_mask = 0,
        .trigger_panic  = true
    };
    esp_err_t result;

    if (timeout_ms == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    result = esp_task_wdt_init(&config);
    if (result == ESP_ERR_INVALID_STATE)
    {
        result = esp_task_wdt_reconfigure(&config);
    }
    if (result != ESP_OK)
    {
        return HAL_STATUS_ERROR;
    }

    return HAL_STATUS_OK;
}

hal_status_t hal_iwdg_register_current_task(void)
{
    if (esp_task_wdt_status(NULL) == ESP_OK)
    {
        return HAL_STATUS_OK;
    }
    if (esp_task_wdt_add(NULL) != ESP_OK)
    {
        return HAL_STATUS_ERROR;
    }

    return HAL_STATUS_OK;
}

void hal_iwdg_feed(void)
{
    (void)esp_task_wdt_reset();
}
