#ifndef OSAL_CONFIG_H
#define OSAL_CONFIG_H

/* OS 适配层负责提供 FreeRTOS 配置。
 * - ESP-IDF：FreeRTOS 固定可用，调度器在 app_main 之前已经启动。
 * - 其他芯片：由 User/06_os 下的适配代码提供 FreeRTOSConfig.h
 *   FREERTOS_ENABLED，最终仍由 OSAL_USE_RTOS 控制。
 */

#if defined(ESP_PLATFORM)

#ifndef OSAL_USE_RTOS
#define OSAL_USE_RTOS 1
#endif

#else

#include "FreeRTOSConfig.h"

#ifndef OSAL_USE_RTOS
#define OSAL_USE_RTOS FREERTOS_ENABLED
#endif

#endif

#endif
