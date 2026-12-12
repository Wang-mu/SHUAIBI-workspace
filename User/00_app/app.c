#include "app.h"

#include "app_config.h"
#include "led.h"
#include "log.h"
#include "osal.h"
#include "sys_init.h"

#include <stddef.h>

/* ========================== LED 闪烁 Demo ==========================
 * 分层示范：app 层只依赖 led 驱动接口；引脚配置在 app_config.h；
 * led 驱动经 HAL GPIO 操作硬件，完全不碰寄存器。
 * ================================================================== */

static led_t s_led =
{
    {
        { BOARD_LED1_PORT, BOARD_LED1_PIN },
        BOARD_LED1_ACTIVE_LEVEL
    }
};

void app_init(void)
{
    log_init();

    if (led_init(&s_led) != HAL_STATUS_OK)
    {
        log_error("APP: LED init failed (check BOARD_LED1_PIN)");
        while (1)
        {
        }
    }

    log_info("APP: LED demo init OK, pin=%u", (unsigned)BOARD_LED1_PIN);
}

#if OSAL_USE_RTOS
static void app_task(void *argument)
{
    (void)argument;

    sys_watchdog_start();

    for (;;)
    {
        sys_watchdog_feed();

        (void)led_toggle(&s_led);
        log_info("APP: LED toggle, tick=%u", (unsigned)sys_get_tick());

        osal_delay_ms(APP_LED_BLINK_MS);
    }
}
#endif

void app_start(void)
{
#if OSAL_USE_RTOS
    if (osal_task_create(NULL, "app", app_task, NULL,
                         APP_TASK_STACK_SIZE, 2U) != OSAL_OK)
    {
        while (1)
        {
        }
    }

    osal_start_scheduler();
#else
    sys_watchdog_start();
    for (;;)
    {
        sys_watchdog_feed();
        (void)led_toggle(&s_led);
        log_info("APP: LED toggle, tick=%u", (unsigned)sys_get_tick());
        sys_delay_ms(APP_LED_BLINK_MS);
    }
#endif
}
