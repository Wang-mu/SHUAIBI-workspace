#include "app.h"

#include "app_config.h"
#include "log.h"
#include "osal.h"
#include "service_display.h"
#include "service_selftest.h"
#include "sys_init.h"

#include <stddef.h>

/* ========================== 应用入口调度 ==========================
 * 调用链：App -> Service -> Driver -> HAL
 * app 只负责启动服务和调度，不直接包含驱动或 HAL 接口。
 * 主循环只有一份：有系统时 osal_run 建任务，裸机时直接运行。
 * ================================================================== */

static void app_halt(void)
{
    for (;;)
    {
    }
}

static void app_task(void *argument)
{
    (void)argument;

    sys_watchdog_start();

    for (;;)
    {
        uint32_t now_ms = osal_get_tick_ms();

        sys_watchdog_feed();
        service_selftest_process(now_ms);
        service_display_process(now_ms);
        osal_delay_ms(APP_SERVICE_POLL_MS);
    }
}

void app_init(void)
{
    log_init();

    if (service_selftest_init() != 0)
    {
        log_error("APP: selftest init failed");
        app_halt();
    }

    if (service_display_init() != 0)
    {
        log_error("APP: display init failed");
        app_halt();
    }
}

void app_start(void)
{
    osal_run(app_task, NULL, APP_TASK_STACK_SIZE, 2U);
}
