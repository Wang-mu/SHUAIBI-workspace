# 芯片端口

每个项目只面向一种芯片，`Ports/` 下不再按芯片名分层。当前模板是 ESP32 项目，
所以这里直接放该芯片的依赖、构建入口和工具：

```text
Ports/
├─ vendor/                 # 厂商依赖：ESP-IDF SDK、工具链（目录联接）
├─ Project/
│  └─ ESP-IDF/             # 构建入口，类似 STM32 的 Project/MDK-ARM
└─ tools/                  # ESP32 专用编译、烧录脚本
```

这里不放应用代码、HAL 实现、OS 适配代码，也不放板级资源。它们全部在
`User/` 中：

- `User/02_board/`：`board.h`、`port_config.h`
- `User/03_driver/wifi_native/`：ESP32 原生 WiFi 实现
- `User/04_hal/impl_esp32/`：ESP32 HAL 实现
- `User/06_os/osal/`：OSAL 接口和 ESP32/FreeRTOS 适配
- `User/00_app/main.c`：`app_entry()` 和 ESP-IDF 的 `app_main()`

`Project/ESP-IDF/main/CMakeLists.txt` 只是 ESP-IDF 要求的 `main` 组件，
负责把 `User/` 下的源文件加入构建，不放第二份业务入口。

换芯片时整体替换 `Ports/`，同时替换 `User/` 中对应芯片的板级、HAL、OS
和原生驱动适配代码；`User/` 中的业务代码不需要改。
