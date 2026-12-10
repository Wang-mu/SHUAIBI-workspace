#ifndef HAL_ENCODER_H
#define HAL_ENCODER_H

#include <stdint.h>
#include "hal_gpio.h"
#include "hal_types.h"

/* ========================== HAL ENCODER 接口（芯片无关） ==========================
 *
 * 位置：04_hal/hal_api/ = 芯片无关接口层，不包含任何具体芯片头文件。
 * 实现：04_hal/impl_<chip>/hal_encoder.c。
 *       当前 ESP32 实现把 HAL_ENCODER_1 落到 PCNT 正交解码。
 *
 * 职责：A/B 两相交给定时器硬件正交解码，Z 相（零位）用外部中断累加圈数。
 *       上层只读原始计数和零位次数，不需要知道具体芯片的外设和中断映射。
 *
 * 计数方向：A 超前 B 时计数增加；反了就在配置里对调 A/B（等价于交换接线）。
 * 分辨率：四倍频，A/B 每变化一个完整周期计 4 个数（具体芯片实现决定）。
 * ============================================================================ */

typedef enum
{
    HAL_ENCODER_1 = 0
} hal_encoder_id_t;

typedef struct
{
    hal_encoder_id_t id;
    hal_gpio_t a;                   /* A 相，必须落在该定时器的 CH1/CH2 引脚上 */
    hal_gpio_t b;                   /* B 相，必须落在该定时器的 CH1/CH2 引脚上 */
    hal_gpio_t z;                   /* Z / INDEX 相，必须使用 pin 0（EXTI0） */
    hal_gpio_level_t z_active_level;/* Z 相有效电平，常见为低有效 */
    uint8_t preemption_priority;
    uint8_t sub_priority;
} hal_encoder_config_t;

typedef struct
{
    hal_encoder_id_t id;
    volatile uint32_t index_count;  /* Z 相中断次数，ISR 内累加 */
    uint8_t initialized;
} hal_encoder_t;

hal_status_t hal_encoder_init(hal_encoder_t *self,
                              const hal_encoder_config_t *config);
int16_t      hal_encoder_get_raw(const hal_encoder_t *self);
void         hal_encoder_clear_raw(hal_encoder_t *self);
uint32_t     hal_encoder_get_index_count(const hal_encoder_t *self);
void         hal_encoder_clear_index_count(hal_encoder_t *self);

#endif /* HAL_ENCODER_H */
