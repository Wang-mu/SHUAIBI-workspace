#ifndef OSAL_CONFIG_H
#define OSAL_CONFIG_H

/* 本工程使用 FreeRTOS。其他平台移植时可显式指定 OSAL_USE_RTOS=0。 */
#ifndef OSAL_USE_RTOS
#define OSAL_USE_RTOS 1
#endif

/* ESP-IDF 在 app_main 之前已启动调度器，禁止选择裸机分支。 */
#if defined(ESP_PLATFORM) && (OSAL_USE_RTOS != 1)
#error "ESP-IDF requires OSAL_USE_RTOS=1"
#endif

#endif /* OSAL_CONFIG_H */
