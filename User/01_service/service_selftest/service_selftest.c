#include "service_selftest.h"

#include "board.h"
#include "led.h"
#include "log.h"
#include "service_selftest_config.h"

static led_t s_led =
{
    .gpio =
    {
        .gpio = { BOARD_LED1_PORT, BOARD_LED1_PIN },
        .active_level = BOARD_LED1_ACTIVE_LEVEL
    }
};

static uint32_t s_last_toggle_ms;
static uint8_t s_started;

int service_selftest_init(void)
{
    s_started = 0U;
    s_last_toggle_ms = 0U;

    if (led_init(&s_led) != HAL_STATUS_OK)
    {
        log_error("SELFTEST: LED init failed (pin=%u)", (unsigned)BOARD_LED1_PIN);
        return -1;
    }

    s_started = 1U;
    log_info("SELFTEST: LED init OK, pin=%u", (unsigned)BOARD_LED1_PIN);
    return 0;
}

void service_selftest_process(uint32_t now_ms)
{
    if (s_started != 0U &&
        (uint32_t)(now_ms - s_last_toggle_ms) >= SERVICE_SELFTEST_BLINK_MS)
    {
        s_last_toggle_ms = now_ms;

        if (led_toggle(&s_led) != HAL_STATUS_OK)
        {
            log_error("SELFTEST: LED toggle failed");
        }
        else
        {
            log_info("SELFTEST: LED toggle, tick=%u", (unsigned)now_ms);
        }
    }
}
