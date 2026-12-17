# OSAL

最小操作系统适配层。上层只 include `osal.h`，不直接依赖 `FreeRTOS.h`。

## 唯一开关

`OSAL_USE_RTOS` 只在 `osal_config.h` 中决定，应用、服务、驱动层都不出现这个宏：

- ESP-IDF：固定为 1，因为 FreeRTOS 在 `app_main` 之前就已经运行，关不掉。
- 其他端口：构建系统可以显式传入 `OSAL_USE_RTOS`；未传入时检测
  `FreeRTOSConfig.h`，存在则按 `FREERTOS_ENABLED` 判断，不存在则按裸机编译。

## 应用启动

应用只调用一次：

```c
osal_run(app_task, NULL, APP_TASK_STACK_SIZE, 2U);
```

- 有系统：创建主任务并启动调度器；ESP-IDF 的调度器已运行，创建后直接返回。
- 裸机：直接调用 `app_task`，`osal_delay_ms()` 使用 HAL tick 忙等。

`app_task` 里只有一份 `for (;;)`，不写 `#if OSAL_USE_RTOS`。

## 能力差异

`osal_task_create` 和 mutex 是 RTOS 专用能力；裸机下返回 `OSAL_UNSUPPORTED`。
业务默认写成“服务 process() 轮询”，这样两种模式都能跑。
