# OSAL

最小操作系统适配层。上层只 include `osal.h`，不直接依赖 `FreeRTOS.h`。

- `OSAL_USE_RTOS = 0`：tick、延时、临界区走 `05_system` 的裸机实现。
- `OSAL_USE_RTOS = 1`：tick、延时、临界区、mutex、task 走 FreeRTOS。

单一开关在 `04_hal/hal_api/hal_config.h` 的 `HAL_USE_RTOS`；
`OSAL_USE_RTOS` 和 FreeRTOS 的 `FREERTOS_ENABLED` 都由它派生，不要在业务代码里重复定义。
