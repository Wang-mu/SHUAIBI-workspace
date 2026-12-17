#ifndef HAL_SYSTEM_H
#define HAL_SYSTEM_H

#include <stdint.h>
#include "hal_types.h"

/* ========================== HAL 系统服务接口（芯片无关） ==========================
 *
 * 位置：04_hal/hal_api/ = 芯片无关接口层，不包含任何具体芯片头文件。
 * 实现：04_hal/impl_<chip>/。
 *       当前 ESP32 实现使用 esp_timer 提供毫秒时基，esp_task_wdt 提供看门狗。
 *
 * 05_system 通过本头调用 HAL，不直接 include 具体芯片的 hal.h。
 * 换芯片时本头保持稳定，替换 04_hal/impl_<chip>/ 下的实现即可。
 * ============================================================================ */

typedef void (*hal_systick_hook_t)(void);

void     hal_nvic_init(uint8_t priority_group); /* NVIC 优先级分组初始化（0~4） */
void     hal_systick_init(void);    /* 系统时基初始化（1ms tick） */
uint32_t hal_get_tick(void);        /* 系统毫秒计数 */
void     hal_delay_ms(uint32_t ms); /* 毫秒级阻塞延时（依赖 RTOS 调度） */

void     hal_irq_disable(void);     /* 全局中断关闭（裸机临界区） */
void     hal_irq_enable(void);      /* 全局中断恢复 */

/**
 * @brief 注册 SysTick（1ms）通用钩子；传 NULL 取消注册
 *
 * 钩子在中断上下文执行，实现必须短小、不能阻塞。HAL 本身不关心钩子用途，
 * 也不直接依赖 Logger、RTEdbg 或其他上层组件。
 */
void     hal_systick_set_hook(hal_systick_hook_t hook);

hal_status_t hal_iwdg_init(uint32_t timeout_ms); /* 独立看门狗初始化（超时单位 ms） */
hal_status_t hal_iwdg_register_current_task(void); /* 把当前任务注册到任务看门狗 */
void     hal_iwdg_feed(void);       /* 喂狗 */

#endif /* HAL_SYSTEM_H */
