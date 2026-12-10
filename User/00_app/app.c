#include "app.h"

#include "app_config.h"
#include "board.h"
#include "encoder.h"
#include "key.h"
#include "led.h"
#include "log.h"
#include "log_uart.h"
#include "osal.h"
#include "sys_init.h"
#include "uart.h"
#if APP_WIFI_ENABLE
#include "wifi.h"
#endif
#if APP_WIFI_NATIVE_ENABLE
#include "wifi_native.h"
#endif
#include <stddef.h>

typedef struct
{
    uint32_t tick;
    uint32_t last_beat;
    uint32_t heartbeat_tick;
    uint32_t last_encoder_tick;
    uint32_t last_encoder_z;
    uint8_t  heartbeat_requested;
    uint8_t  encoder_report_requested;
    uint8_t  wifi_test_pending;
} app_ctx_t;

static app_ctx_t s_app;

static const uart_config_t s_console_uart_config =
{
    BOARD_UART_CONSOLE_ID,
    { BOARD_UART_CONSOLE_TX_PORT, BOARD_UART_CONSOLE_TX_PIN },
    { BOARD_UART_CONSOLE_RX_PORT, BOARD_UART_CONSOLE_RX_PIN },
    APP_UART_BAUDRATE,
    APP_UART_IRQ_PREEMPTION,
    APP_UART_IRQ_SUB
};

static const hal_gpio_config_t s_led1_config =
{
    { BOARD_LED1_PORT, BOARD_LED1_PIN },
    BOARD_LED1_ACTIVE_LEVEL
};

#if APP_KEY_ENABLE
static const key_config_t s_key1_config =
{
    {
        { BOARD_KEY1_PORT, BOARD_KEY1_PIN },
        BOARD_KEY1_ACTIVE_LEVEL
    },
    APP_KEY_DEBOUNCE_MS
};
#endif

#if APP_ENCODER_ENABLE
static const encoder_config_t s_encoder_config =
{
    {
        HAL_ENCODER_1,
        { BOARD_ENCODER_A_PORT, BOARD_ENCODER_A_PIN },
        { BOARD_ENCODER_B_PORT, BOARD_ENCODER_B_PIN },
        { BOARD_ENCODER_Z_PORT, BOARD_ENCODER_Z_PIN },
        BOARD_ENCODER_Z_ACTIVE_LEVEL,
        APP_ENCODER_IRQ_PREEMPTION,
        APP_ENCODER_IRQ_SUB
    },
    APP_ENCODER_PPR
};
#endif

#if APP_WIFI_ENABLE
static const wifi_config_t s_wifi_config =
{
    {
        BOARD_WIFI_UART_ID,
        { BOARD_WIFI_UART_TX_PORT, BOARD_WIFI_UART_TX_PIN },
        { BOARD_WIFI_UART_RX_PORT, BOARD_WIFI_UART_RX_PIN },
        APP_WIFI_BAUDRATE,
        APP_WIFI_IRQ_PREEMPTION,
        APP_WIFI_IRQ_SUB
    },
    APP_WIFI_COMMAND_TIMEOUT_MS
};
#endif

static hal_status_t app_device_init(void);
static void app_run_once(void);
static void app_tick(void);
static void app_input(void);
static void app_process(void);
static void app_output(void);

static void app_fault_indicator(uint8_t on);
#if APP_WIFI_ENABLE
static void app_wifi_test(void);
#endif

#if PORT_LOG_UART_REDIRECT
static void app_console_write_byte(uint8_t byte)
{
    (void)uart_send_byte(uart_get_default(), byte);
}
#endif

void app_init(void)
{
    uart_t *console_uart = uart_get_default();
    hal_status_t status;

    status = uart_init(console_uart, &s_console_uart_config);
    if (status != HAL_STATUS_OK)
    {
        while (1)
        {
        }
    }

#if PORT_LOG_UART_REDIRECT
    log_uart_init(app_console_write_byte);
#endif
    log_init();
    log_info("MAIN: UART ready");

    if (app_device_init() != HAL_STATUS_OK)
    {
        log_error("MAIN: device initialization failed");
        while (1)
        {
        }
    }
}

#if OSAL_USE_RTOS
static void app_task(void *argument)
{
    (void)argument;

    sys_watchdog_start();

    for (;;)
    {
        app_run_once();
        osal_delay_ms(1U);
    }
}
#endif

void app_start(void)
{
#if OSAL_USE_RTOS
    if (osal_task_create(NULL, "app", app_task, NULL, APP_TASK_STACK_SIZE, 2U) != OSAL_OK)
    {
        while (1)
        {
        }
    }

    osal_start_scheduler();
#else
    while (1)
    {
        app_run_once();
    }
#endif
}

static void app_run_once(void)
{
    app_tick();
    app_input();
    app_process();
    app_output();
}

static hal_status_t app_device_init(void)
{
    led_t *led = led_get_default();
    hal_status_t status = led_init(led, &s_led1_config);

    if (status != HAL_STATUS_OK)
    {
        log_error("LED init failed: %d", (int)status);
        return status;
    }

    log_info("LED init OK");
    sys_fault_indicator_register(app_fault_indicator);

    status = led_on(led);
    if (status == HAL_STATUS_OK)
    {
        log_info("LED on: OK");
    }
    else
    {
        log_error("LED on: failed");
    }

    if (status != HAL_STATUS_OK)
    {
        return status;
    }

#if APP_WIFI_NATIVE_ENABLE
    status = wifi_native_init();
    if (status != HAL_STATUS_OK)
    {
        log_warn("WIFI: native init failed: %d", (int)status);
    }
    else
    {
        (void)wifi_native_connect(APP_WIFI_NATIVE_SSID, APP_WIFI_NATIVE_PASSWORD);
        log_info("WIFI: connecting to %s", APP_WIFI_NATIVE_SSID);
    }
#endif

#if APP_ENCODER_ENABLE
    status = encoder_init(encoder_get_default(), &s_encoder_config);
    if (status != HAL_STATUS_OK)
    {
        log_error("ENC: init failed: %d", (int)status);
    }
    else
    {
        log_info("ENC: ready, ppr=%u, counts/rev=%lu",
                 (unsigned)APP_ENCODER_PPR,
                 (unsigned long)((uint32_t)APP_ENCODER_PPR * 4U));
    }
#endif

#if APP_KEY_ENABLE
    status = key_init(key_get_default(), &s_key1_config);
    if (status != HAL_STATUS_OK)
    {
        log_error("KEY: init failed: %d", (int)status);
    }
    else
    {
        log_info("KEY: ready");
    }
#endif

#if APP_WIFI_ENABLE
    status = wifi_init(wifi_get_default(), &s_wifi_config);
    if (status != HAL_STATUS_OK)
    {
        log_warn("WIFI: UART init failed: %d", (int)status);
    }
    else
    {
        log_info("WIFI: UART ready, waiting for AT self-test");
        s_app.wifi_test_pending = 1U;
    }
#endif

    return HAL_STATUS_OK;
}

#if APP_WIFI_ENABLE
static void app_wifi_test(void)
{
    wifi_t *wifi = wifi_get_default();
    hal_status_t status = wifi_test(wifi);

    if (status != HAL_STATUS_OK)
    {
        log_warn("WIFI: no AT response (%d), check 3.3V/GND/PA2/PA3", (int)status);
        return;
    }

    log_info("WIFI: AT OK");

    status = wifi_get_version(wifi);
    if (status == HAL_STATUS_OK)
    {
        log_info("WIFI version:\r\n%s", wifi_get_response(wifi));
    }
    else
    {
        log_warn("WIFI: AT+GMR failed (%d)", (int)status);
    }
}
#endif

static void app_fault_indicator(uint8_t on)
{
    led_t *led = led_get_default();

    if (on != 0U)
    {
        (void)led_on(led);
    }
    else
    {
        (void)led_off(led);
    }
}

static void app_tick(void)
{
    sys_watchdog_feed();
}

static void app_input(void)
{
    s_app.tick = sys_get_tick();
}

static void app_process(void)
{
#if APP_KEY_ENABLE
    key_process(key_get_default(), s_app.tick);
#endif

#if APP_ENCODER_ENABLE
    encoder_process(encoder_get_default());

    if (s_app.tick - s_app.last_encoder_tick >= APP_ENCODER_REPORT_PERIOD_MS)
    {
        s_app.last_encoder_tick = s_app.tick;
        s_app.encoder_report_requested = 1U;
    }
#endif

#if APP_WIFI_ENABLE
    if (s_app.wifi_test_pending != 0U)
    {
        s_app.wifi_test_pending = 0U;
        app_wifi_test();
    }
#endif

#if APP_WIFI_NATIVE_ENABLE
    {
        static uint8_t logged = 0U;

        if (logged == 0U && wifi_native_is_connected() != 0U)
        {
            logged = 1U;
            log_info("WIFI: connected, ip=%s", wifi_native_get_ip());
        }
    }
#endif

    /* 每秒一次心跳，验证日志管道 */
    if (s_app.tick - s_app.last_beat >= APP_HEARTBEAT_PERIOD_MS)
    {
        s_app.last_beat = s_app.tick;
        s_app.heartbeat_requested = 1U;
        s_app.heartbeat_tick = s_app.tick;
    }
}

static void app_output(void)
{
#if APP_KEY_ENABLE
    {
        key_event_t event = key_take_event(key_get_default());

        if (event == KEY_EVENT_PRESSED)
        {
            log_info("KEY1: pressed");
        }
        else if (event == KEY_EVENT_RELEASED)
        {
            log_info("KEY1: released");
        }
    }
#endif

#if APP_ENCODER_ENABLE
    if (s_app.encoder_report_requested != 0U)
    {
        encoder_t *encoder = encoder_get_default();
        int32_t delta;
        uint32_t index_count;

        s_app.encoder_report_requested = 0U;
        delta       = encoder_take_delta(encoder);
        index_count = encoder_get_index_count(encoder);

        /* 没转动就不刷屏；Z 相变化也单独打一行 */
        if (delta != 0 || index_count != s_app.last_encoder_z)
        {
            s_app.last_encoder_z = index_count;
            log_info("ENC: count=%ld delta=%ld z=%lu",
                     (long)encoder_get_count(encoder),
                     (long)delta,
                     (unsigned long)index_count);
        }
    }
#endif

    if (s_app.heartbeat_requested)
    {
        s_app.heartbeat_requested = 0U;
        log_info("MAIN: heartbeat, tick=%u", (unsigned)s_app.heartbeat_tick);
        log_debug("loop running, tick=%u", (unsigned)sys_get_tick());
    }
}
