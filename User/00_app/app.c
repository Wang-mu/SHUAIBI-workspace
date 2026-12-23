#include "app.h"

#include "app_config.h"
#include "log.h"
#include "osal.h"
#include "service_display.h"
#include "service_link.h"
#include "service_ota.h"
#include "service_selftest.h"
#include "service_uart.h"
#include "sys_init.h"

#include <stddef.h>
#include <stdlib.h>

/* 周期到点判定：只把相位推进到当前周期，不补偿回放过期槽位。
 *
 * RTOS 下主任务可能被高优先级任务、互斥量或 SPI 刷屏耽搁数毫秒，
 * 若按经过的 tick 逐个补跑，采样/积分类业务会在同一时刻执行多次，
 * 造成控制量阶跃。落后超过一个周期时直接丢弃过期相位；正常到点时
 * 用绝对值推进 last_ms，避免 last_ms = now_ms 带来的周期漂移。
 * 差值比较对 uint32_t 回绕安全。 */
static int app_period_elapsed(uint32_t now_ms, uint32_t *last_ms,  uint32_t period_ms)
{
    uint32_t elapsed = now_ms - *last_ms;

    if (elapsed < period_ms)
    {
        return 0;
    }

    if (elapsed >= (period_ms * 2U))
    {
        *last_ms = now_ms;
    }
    else
    {
        *last_ms += period_ms;
    }
    return 1;
}

/* 控制类周期业务的落点（对应旧工程 1ms/5ms/10ms 槽位中的采样与运算）。
 * 旧工程业务函数尚未迁入；迁入时按 process(now_ms) 风格用时间戳比较
 * 自己的周期即可，不要再引入整除分频或逐 tick 回放。 */
static void app_ctrl_process(uint32_t now_ms)
{
    (void)now_ms;
}

static void app_init(void)
{
    log_init();
    log_info("APP: boot");

    if (service_selftest_init() != 0)
    {
        log_error("APP: selftest init failed");
        abort();
    }

    if (service_display_init() != 0)
    {
        log_error("APP: display init failed");
        abort();
    }

    if (service_uart_init() != 0)
    {
        log_warn("APP: uart init failed, display keeps running");
    }
    else
    {
#if APP_UART_STARTUP_BANNER
        if (service_uart_send_string("ESP32 UART ready\r\n") != 0)
        {
            log_warn("APP: uart banner send failed");
        }
#endif
        /* 链路层消费 service_uart 的字节流，OTA 服务注册到链路层。 */
        if (service_link_init() != 0)
        {
            log_warn("APP: link init failed, comm disabled");
        }
        else if (service_ota_init() != 0)
        {
            log_warn("APP: ota init failed, upgrade disabled");
        }
    }

    log_info("APP: init done");
}

static void display_process(uint32_t now_ms)
{
    service_selftest_process(now_ms);
    service_display_process(now_ms);
}

static void comm_process(uint32_t now_ms)
{
    service_link_process(now_ms);
    service_ota_process(osal_get_tick_ms());
}

/* 每个服务组只有一个执行者。处理超时后至少让出一个 tick，不追补过期周期。 */
static void run_periodic(void (*process)(uint32_t), uint32_t period_ms)
{
    uint32_t last_ms = osal_get_tick_ms();

    for (;;)
    {
        uint32_t elapsed = osal_get_tick_ms() - last_ms;
        osal_delay_ms(elapsed < period_ms ? period_ms - elapsed : 1U);
        sys_watchdog_feed();
        uint32_t now_ms = osal_get_tick_ms();
        if (app_period_elapsed(now_ms, &last_ms, period_ms))
        {
            process(now_ms);
        }
    }
}

static void display_task(void *arg)
{
    (void)arg;
    sys_watchdog_start();
    run_periodic(display_process, APP_SERVICE_POLL_MS);
}

static void comm_task(void *arg)
{
    (void)arg;
    sys_watchdog_start();
    run_periodic(comm_process, APP_COMM_POLL_MS);
}

static void app_task(void *arg)
{
    (void)arg;
    sys_watchdog_start();
    app_init();

    osal_status_t status = osal_task_create(NULL, "display", display_task, NULL,
                                            APP_DISPLAY_STACK_SIZE, APP_DISPLAY_PRIORITY);
    if (status == OSAL_UNSUPPORTED)
    {
        /* 裸机端口按相同周期协作轮询。 */
        uint32_t ctrl = osal_get_tick_ms();
        uint32_t display = ctrl;
        uint32_t comm = ctrl;
        for (;;)
        {
            uint32_t now = osal_get_tick_ms();
            sys_watchdog_feed();
            if (app_period_elapsed(now, &ctrl, APP_CTRL_POLL_MS))
            {
                app_ctrl_process(now);
            }
            if (app_period_elapsed(now, &comm, APP_COMM_POLL_MS))
            {
                comm_process(now);
            }
            if (app_period_elapsed(now, &display, APP_SERVICE_POLL_MS))
            {
                display_process(now);
            }
            osal_delay_ms(1U);
        }
    }
    if (status != OSAL_OK ||
        osal_task_create(NULL, "comm", comm_task, NULL,
                         APP_COMM_STACK_SIZE, APP_COMM_PRIORITY) != OSAL_OK)
    {
        log_error("APP: worker creation failed");
        abort();
    }
    run_periodic(app_ctrl_process, APP_CTRL_POLL_MS);
}

void app_start(void)
{
    osal_run(app_task, NULL, APP_TASK_STACK_SIZE, APP_CTRL_PRIORITY);
}
