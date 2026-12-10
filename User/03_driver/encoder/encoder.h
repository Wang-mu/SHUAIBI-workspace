#ifndef DRIVER_ENCODER_H
#define DRIVER_ENCODER_H

#include <stdint.h>
#include "hal_encoder.h"

/* ========================== DRIVER ENCODER 层 ==========================
 *
 * 职责：在 HAL 原始计数之上维护有符号多圈计数，处理 16 位计数器回绕。
 * 硬件访问全部通过 HAL ENCODER 完成，本层不碰寄存器。
 *
 * 调用链：App / Service → Driver_ENCODER → HAL_ENCODER → 定时器/EXTI
 * 默认实例由本驱动持有，调用方通过 encoder_get_default() 使用。
 *
 * 计数说明：count 是四倍频后的原始计数，每圈计数 = ppr * 4。
 *           ppr 只用于换算，不参与计数；填错不影响计数，只影响换算结果。
 * ====================================================================== */

typedef struct
{
    hal_encoder_config_t hal;
    uint16_t ppr;                   /* 编码器每圈线数（铭牌 PPR） */
} encoder_config_t;

typedef struct
{
    hal_encoder_t hal;
    int16_t last_raw;
    int32_t count;                  /* 有符号多圈计数，四倍频 */
    int32_t delta;                  /* 自上次取 delta 以来的增量 */
    uint16_t ppr;
    uint8_t ready;
} encoder_t;

encoder_t   *encoder_get_default(void);
hal_status_t encoder_init(encoder_t *self, const encoder_config_t *config);
void         encoder_process(encoder_t *self);
int32_t      encoder_get_count(const encoder_t *self);
int32_t      encoder_take_delta(encoder_t *self);
uint32_t     encoder_get_index_count(const encoder_t *self);
void         encoder_reset(encoder_t *self);

#endif /* DRIVER_ENCODER_H */
