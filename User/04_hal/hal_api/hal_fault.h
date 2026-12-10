#ifndef HAL_FAULT_H
#define HAL_FAULT_H

#include <stdint.h>

/* ========================== 故障指示接口 ==========================
 *
 * 故障处理发生在中断上下文中，不能依赖业务层或动态内存。
 * 这里只定义“谁负责点亮/熄灭故障指示灯”的回调；具体灯在哪里由 App
 * 在初始化阶段注册，HAL 不包含 Board，也不硬编码 PC13。
 *
 * 未注册回调时，故障处理仍然会停在安全循环里，只是没有视觉指示。
 * ================================================================= */

typedef enum
{
    HAL_FAULT_HARD = 0,
    HAL_FAULT_MEMORY,
    HAL_FAULT_BUS,
    HAL_FAULT_USAGE
} hal_fault_t;

/* on != 0 点亮，on == 0 熄灭；回调必须短小且可在中断上下文执行。 */
typedef void (*hal_fault_indicator_t)(uint8_t on);

void hal_fault_indicator_register(hal_fault_indicator_t indicator);

/* 进入指定故障的永久指示循环，不返回。 */
void hal_fault_indicator_run(hal_fault_t fault);

#endif /* HAL_FAULT_H */
