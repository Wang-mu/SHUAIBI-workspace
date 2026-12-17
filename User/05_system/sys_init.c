#include "sys_init.h"
#include "hal_fault.h"
#include "hal_system.h"
#include "osal.h"
#include "sys_config.h"

/* ========================== 系统初始化 ==========================
 *
 * 只调用 HAL / OSAL 接口，不直接包含 stm32f10x.h 或操作寄存器。
 * 是否使用 OS 只由 OSAL_USE_RTOS 决定；本文件不再复制裸机/RTOS
 * 的延时和临界区实现，统一转给 OSAL。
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
    return osal_get_tick_ms();
}

void sys_delay_ms(uint32_t ms)
{
    osal_delay_ms(ms);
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
    osal_critical_enter();
}

void sys_critical_exit(void)
{
    osal_critical_exit();
}
