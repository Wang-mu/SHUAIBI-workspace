#ifndef LOG_CONFIG_H
#define LOG_CONFIG_H

/* 0 = 关闭对应后端，1 = 启用。关闭后 log_* 接口仍可调用，但输出为空。 */
#ifndef LOG_USE_RTT
#define LOG_USE_RTT     0
#endif

#ifndef LOG_USE_RTEDBG
#define LOG_USE_RTEDBG  0
#endif

#ifndef LOG_USE_UART
#define LOG_USE_UART    1
#endif

#if ((LOG_USE_RTT != 0) && (LOG_USE_RTT != 1))
#error "LOG_USE_RTT must be 0 or 1"
#endif

#if ((LOG_USE_RTEDBG != 0) && (LOG_USE_RTEDBG != 1))
#error "LOG_USE_RTEDBG must be 0 or 1"
#endif

#if ((LOG_USE_UART != 0) && (LOG_USE_UART != 1))
#error "LOG_USE_UART must be 0 or 1"
#endif

/* 文本日志后端优先级：RTT > UART。UART 通过 printf -> fputc 重定向。 */

#endif
