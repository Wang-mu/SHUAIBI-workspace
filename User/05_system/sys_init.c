#include "sys_init.h"
#include "hal_fault.h"
#include "hal_system.h"
#include "osal.h"
#include "sys_config.h"

#include <stdlib.h>

void sys_init(void)
{
    hal_system_init();
    osal_init();
    if (hal_iwdg_init(SYS_IWDG_TIMEOUT_MS) != HAL_STATUS_OK)
    {
        abort();
    }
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
    if (hal_iwdg_register_current_task() != HAL_STATUS_OK)
    {
        abort();
    }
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
