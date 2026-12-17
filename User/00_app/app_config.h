#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* ============================ 应用配置 ============================
 *
 * 应用参数集中在本文件；板级引脚映射放在 User/02_board/board.h。
 * 芯片底层适配放在 User/04_hal/impl_*，OS 适配放在 User/06_os/。
 * ====================================================================== */

/* 应用主任务栈大小（字节）。OSAL 负责换算成目标系统的栈单位。 */
#ifndef APP_TASK_STACK_SIZE
#define APP_TASK_STACK_SIZE             4096U
#endif

/* 应用服务轮询周期（毫秒）：服务按自己的周期处理业务。 */
#ifndef APP_SERVICE_POLL_MS
#define APP_SERVICE_POLL_MS     10U
#endif

#endif
