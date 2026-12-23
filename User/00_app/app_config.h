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

/* 控制类业务轮询周期（毫秒）：采样式业务单独成槽，与显示刷新隔离。
 * 时间源为 osal_get_tick_ms()，周期到点用时间戳比较，不做 tick 回放。 */
#ifndef APP_CTRL_POLL_MS
#define APP_CTRL_POLL_MS        1U
#endif

/* 应用服务轮询周期（毫秒）：服务按自己的周期处理业务。 */
#ifndef APP_SERVICE_POLL_MS
#define APP_SERVICE_POLL_MS     10U
#endif

/* 通信与 OTA 串行处理，避免跨任务共享升级状态。 */
#ifndef APP_COMM_POLL_MS
#define APP_COMM_POLL_MS        2U
#endif
#define APP_CTRL_PRIORITY       5U
#define APP_COMM_PRIORITY       4U
#define APP_DISPLAY_PRIORITY    2U
#define APP_COMM_STACK_SIZE     6144U
#define APP_DISPLAY_STACK_SIZE  4096U

/* 业务串口初始化后是否发送一条启动提示。 */
#ifndef APP_UART_STARTUP_BANNER
#define APP_UART_STARTUP_BANNER 1
#endif

#endif
