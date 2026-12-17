#ifndef OSAL_CONFIG_H
#define OSAL_CONFIG_H

/* ============================ OSAL 配置 ============================
 *
 * “用不用系统”只在这里决定，应用、服务、驱动层都不出现这个宏。
 * - ESP-IDF：FreeRTOS 固定存在，OSAL_USE_RTOS 固定为 1。
 * - 其他端口：优先使用构建系统传入的 OSAL_USE_RTOS；
 *   未传入时检测 FreeRTOSConfig.h：存在则按 FREERTOS_ENABLED 判断，
 *   不存在则按裸机编译。
 * ================================================================== */

#if defined(ESP_PLATFORM)

#ifndef OSAL_USE_RTOS
#define OSAL_USE_RTOS 1
#endif

#elif defined(OSAL_USE_RTOS)

/* 构建系统已显式指定，保持原值。 */

#elif defined(__has_include)

#if __has_include("FreeRTOSConfig.h")
#include "FreeRTOSConfig.h"
#ifndef OSAL_USE_RTOS
#ifdef FREERTOS_ENABLED
#define OSAL_USE_RTOS FREERTOS_ENABLED
#else
#define OSAL_USE_RTOS 1
#endif
#endif
#else
#define OSAL_USE_RTOS 0
#endif

#else

#define OSAL_USE_RTOS 0

#endif

#endif /* OSAL_CONFIG_H */
