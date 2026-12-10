#include "sys_init.h"
#include "hal_fault.h"
#include "hal_system.h"
#include "osal.h"
#include "sys_config.h"

/* ========================== 系统初始化 ==========================
 *
 * 只调用 HAL / OSAL 接口，不直接包含 stm32f10x.h 或操作寄存器。
 * 裸机模式初始化 1ms SysTick；RTOS 模式由 FreeRTOS 接管 SysTick。
 * ============================================================== */

void sys_init(void)
{
    if (hal_iwdg_init(SYS_IWDG_TIMEOUT_MS) != HAL_STATUS_OK)
    {
        while (1)
        {
        }
    }

#if OSAL_USE_RTOS
    hal_nvic_init(4U);
#else
    hal_nvic_init(2U);
    hal_systick_init();
#endif
}

uint32_t sys_get_tick(void)
{
#if OSAL_USE_RTOS
    return osal_get_tick_ms();
#else
    return hal_get_tick();
#endif
}

void sys_delay_ms(uint32_t ms)
{
#if OSAL_USE_RTOS
    osal_delay_ms(ms);
#else
    uint32_t start = hal_get_tick();

    while ((hal_get_tick() - start) < ms)
    {
    }
#endif
}

void sys_watchdog_feed(void)
{
    hal_iwdg_feed();
}

void sys_watchdog_start(void)
{
    (void)hal_iwdg_register_current_task();
}

void sys_fault_indicator_register(sys_fault_indicator_t indicator)
{
    hal_fault_indicator_register(indicator);
}

void sys_critical_enter(void)
{
#if OSAL_USE_RTOS
    osal_critical_enter();
#else
    hal_irq_disable();
#endif
}

void sys_critical_exit(void)
{
#if OSAL_USE_RTOS
    osal_critical_exit();
#else
    hal_irq_enable();
#endif
}
