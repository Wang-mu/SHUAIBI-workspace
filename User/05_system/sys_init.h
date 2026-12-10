#ifndef SYS_INIT_H
#define SYS_INIT_H

#include <stdint.h>

/* ========================== 系统层接口 ==========================
 *
 * APP 只调用本层接口，不直接调用 HAL。
 * 本层负责系统初始化、系统时基和看门狗喂狗。
 * ================================================================= */

void     sys_init(void);
uint32_t sys_get_tick(void);
void     sys_delay_ms(uint32_t ms);
void     sys_watchdog_start(void);
void     sys_watchdog_feed(void);

/* 注册故障指示灯回调：on != 0 点亮，on == 0 熄灭。 */
typedef void (*sys_fault_indicator_t)(uint8_t on);
void     sys_fault_indicator_register(sys_fault_indicator_t indicator);

/* 裸机临界区；嵌套调用由调用方自行保证。 */
void     sys_critical_enter(void);
void     sys_critical_exit(void);

#endif
