#ifndef DRIVER_KEY_H
#define DRIVER_KEY_H

#include <stdint.h>
#include "hal_gpio.h"

/* ========================== DRIVER KEY 层 ==========================
 *
 * 职责：轮询读取 GPIO 按键，软件消抖，输出“按下/松开”事件。
 * 硬件访问全部通过 HAL GPIO 完成，本层不碰寄存器。
 *
 * 调用链：App → Driver_KEY → HAL_GPIO
 * 默认实例由本驱动持有，调用方通过 key_get_default() 使用。
 *
 * 上拉/下拉由有效电平自动决定：低有效用上拉，高有效用下拉。
 * ================================================================= */

typedef enum
{
    KEY_EVENT_NONE = 0,
    KEY_EVENT_PRESSED,
    KEY_EVENT_RELEASED
} key_event_t;

typedef struct
{
    hal_gpio_config_t gpio;         /* 引脚 + 有效电平 */
    uint16_t debounce_ms;
} key_config_t;

typedef struct
{
    hal_gpio_t gpio;
    hal_gpio_level_t active_level;
    uint16_t debounce_ms;
    uint32_t last_change_ms;
    uint8_t last_sample;
    uint8_t stable_pressed;
    uint8_t pending_event;
    uint8_t initialized;
} key_t;

key_t  *key_get_default(void);
hal_status_t key_init(key_t *self, const key_config_t *config);
void         key_process(key_t *self, uint32_t now_ms);
key_event_t  key_take_event(key_t *self);
uint8_t      key_is_pressed(const key_t *self);

#endif /* DRIVER_KEY_H */
