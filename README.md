# Template

这是一个按“代码 / 依赖”分离的 ESP32 项目模板。`Template` 是项目名，不按芯片命名。

## 目录结构

```text
Template/
├─ User/                           # 所有项目代码
│  ├─ 00_app/                      # main.c、业务入口、应用调度
│  ├─ 01_service/                  # 服务层（LED 自检、显示、时基、业务串口）
│  ├─ 02_board/                    # board.h（引脚映射占位）
│  ├─ 03_driver/                   # 外设驱动层（LED、LCD、Timer、UART）
│  ├─ 04_hal/
│  │  ├─ hal_api/                  # HAL 公共接口
│  │  └─ impl_esp32/               # ESP32 HAL 实现
│  ├─ 05_system/                   # 系统初始化和公共系统逻辑
│  ├─ 06_os/osal/                  # OS 抽象和适配
│  └─ 07_components/               # 日志、算法、通信等公共组件
├─ Ports/                          # 当前项目这一种芯片的依赖和构建入口
│  ├─ Project/ESP-IDF/             # 构建入口，类似 STM32 的 Project/MDK-ARM
│  │  ├─ CMakeLists.txt            # ESP-IDF 工程入口
│  │  ├─ main/CMakeLists.txt       # 收集 User/ 源文件
│  │  ├─ partitions.csv            # 4MB Flash 双 OTA 分区
│  │  └─ sdkconfig.defaults        # ESP-IDF 默认配置
│  ├─ vendor/                      # 厂商依赖：ESP-IDF SDK 和工具链
│  └─ tools/                       # ESP32 编译、烧录脚本
├─ docs/
├─ .vscode/settings.json
├─ .clang-format
├─ .editorconfig
├─ .gitignore
└─ README.md
```

`User/00_app/main.c` 是唯一业务入口。`Ports/Project/ESP-IDF/main/` 只是 ESP-IDF 强制要求的组件目录，里面只有 `CMakeLists.txt`，不放第二份业务 `main.c`。

## 模板说明

本工程保留完整分层框架（app / service / board / driver / hal / system / osal / components / Ports），并保留一个 LED demo 作为分层示范。

- 驱动内容：`User/03_driver/` 保留 `led`、`lcd`、`timer`、`uart`、`flash`；旧工程业务函数尚未迁入，控制类业务在 `app_ctrl_process()` 预留落点。
- 保留 demo：`app.c` 只负责启动和调度 `service_selftest`、`service_display`、`service_link`、`service_ota` 和 `service_uart`；`service_selftest` 通过 LED 验证外设，`service_display` 负责屏幕显示业务。调用链固定为 `App -> Service -> Driver -> HAL`。
- 配置已分界：应用参数放在 `app_config.h`，服务周期放在对应服务的配置头文件，板级引脚映射放在 `02_board/board.h`。
- 恢复旧代码：驱动文件和外设业务都在 git 提交 `995907f` 里，需要时用 `git show 995907f:<文件路径>` 查看或 `git restore --source=995907f -- <路径>` 恢复。
- 点灯自检程序（临时定位板载 LED 引脚用）已归档到 `D:\Projects\_归档\点灯测试_GPIO扫描_20261212`。
- 板级引脚定义位于 `02_board/board.h`，HAL 适配层保持原样；换板时按“分层边界”一节替换对应适配目录即可。

## 通用显示与动画

显示子系统统一放在 `User/03_driver/lcd/`，内部再分职责：

- `lcd.c/.h`：面板控制器层，负责 SPI/GPIO、初始化表、显存窗口和 RGB565 字节序。
- `display.c/.h`：通用显示层，支持图片绘制以及矩形、圆、椭圆、柔光椭圆等程序化图形绘制。
- `animation.c/.h`：帧动画播放器，业务操作 `animation_player_*()`。

屏幕业务放在 `User/01_service/service_display/`：通过图形 API 实时绘制 Eilik 风格机器人眼睛，包括黑色圆形脸、青蓝色柔光椭圆眼。左右眼拥有各自独立的眨眼节奏、轻微视线游移和最小错开时间，不会总是同步动作。App 只调用 `service_display`，不直接接触显示驱动。

- 初始化时清屏并绘制一次脸部和睁眼；后续主循环调用 `service_display_process(now_ms)`，只在某只眼的形状或位置变化时局部重绘该眼，不整屏刷。
- 当前眼睛完全由代码实时生成，不使用图片素材、精灵图或帧图片切换；颜色、尺寸、眨眼间隔、眨眼时长和游移范围集中在 `service_display_config.h`。
- 所有参考尺寸以短边 240 像素为基准，初始化时按实际屏幕短边等比缩放，换分辨率时无需修改绘制代码。
- `service_display_show_eye()` 可把两只眼重置到正面睁眼并重新开始独立动画。`User/07_components/image_assets/` 保留给后续真正的静态图片素材，当前程序化眼睛不依赖它。

换屏幕时只改 `User/02_board/board.h`：

- 改 `BOARD_LCD_WIDTH`、`BOARD_LCD_HEIGHT`、`BOARD_LCD_X_OFFSET`、`BOARD_LCD_Y_OFFSET` 适配分辨率和面板偏移。
- 改 `BOARD_LCD_MADCTL`、`BOARD_LCD_INVERT_COLORS` 适配方向和颜色反相。
- 改 `BOARD_LCD_CONTROLLER`：内置支持 `ST7789V`、`ILI9341`，也可设为 `AUTO` 自动读 ID，并设置 `BOARD_LCD_AUTO_FALLBACK`。
- 新控制器可设为 `CUSTOM`，在板级提供 `lcd_init_command_t` 初始化表，并覆盖 `BOARD_LCD_CUSTOM_INIT` 与 `BOARD_LCD_CUSTOM_INIT_COUNT`。
- 换接线时修改对应的 SPI 和 GPIO 宏，不需要改上层显示或动画代码。

上层传入的图片支持 `IMAGE_FORMAT_RGB565`、`IMAGE_FORMAT_RGB565_BE` 和 `IMAGE_FORMAT_RGB888`，可以是任意尺寸，并支持：

- `DISPLAY_FIT_NONE` 原尺寸定位、`DISPLAY_FIT_CONTAIN` 等比完整显示、`DISPLAY_FIT_COVER` 等比铺满裁剪、`DISPLAY_FIT_STRETCH` 拉伸铺满。
- RGB565 透明色；无背景时跳过透明像素，有背景时与背景色合成。
- 负坐标和超出屏幕区域的自动裁剪。
- 128 像素流式小缓冲，不要求整屏帧缓冲或 PSRAM。

动图通过 `animation_frame_t` 数组描述，每帧包含 `image_t`、位置和 `duration_ms`。`animation_player_init()` 后调用 `animation_player_start()`，主循环持续调用 `animation_player_process(now_ms)` 即可循环播放；还支持暂停、恢复、停止、手动切帧和每帧清屏。

当前只处理已经解码好的像素数据，未集成 PNG/JPEG/GIF 文件解码器。以后接入解码器时，把解码出的帧转换为 `image_t` 后交给动画播放器即可，底层 LCD 驱动不需要改动。

## 时基、定时器与业务串口

- ESP-IDF 下 1ms 时基由 FreeRTOS tick 提供（`CONFIG_FREERTOS_HZ=1000`），统一经 `osal_get_tick_ms()` 读取；不再另设硬件定时器产生 tick，也不按经过的 tick 逐个回放业务槽位。
- 周期业务统一用 `process(now_ms)` 时间戳比较：`app.c` 的 `app_period_elapsed()` 只把相位推进到当前周期，落后超过一个周期就丢弃过期相位（不做补偿回放，避免采样/积分业务在同一时刻执行多次）；控制类业务的落点为 `app_ctrl_process()`，周期配置在 `app_config.h` 的 `APP_CTRL_POLL_MS`。
- ESP-IDF 强制启用 FreeRTOS。主任务 `app`（优先级 5）先注册看门狗再初始化服务，并按 1ms 目标周期运行控制逻辑。控制回调当前留空，实际周期受调度和 Flash 操作影响。
- `display`（优先级 2）每 10ms 处理 LED 自检和显示，`comm`（优先级 4）每 2ms 处理链路和 OTA，每轮最多读取 128 字节。三个任务各自注册并喂任务看门狗。裸机端口继续在主循环中轮询。
- OTA 需要先完成握手，发送端应等上一帧 ACK 后再发下一帧。失联会中止写入，重新握手后从 BEGIN 重试。4MB Flash 使用 `partitions.csv` 中的双 OTA 分区，单个镜像上限为 `0x1E0000` 字节。旧单应用工程须确认当前配置启用自定义分区和回滚，首次迁移需连同引导程序、分区表和应用完整烧录。
- 业务串口由 `User/01_service/service_uart/` 封装，底层是 `User/03_driver/uart/` 的 1024 字节接收环形缓冲；默认使用 UART1：TX=GPIO17、RX=GPIO18、115200 8N1。
- 接 USB-TTL 时要交叉接线：模块 TXD 接 GPIO18，模块 RXD 接 GPIO17，GND 与开发板共地。初始化成功后业务串口会发送 `ESP32 UART ready\r\n`。
- UART0（GPIO43/44）保留给日志和烧录控制台。实际接线不同或需要换串口时，只改 `User/02_board/board.h` 中的 `BOARD_UART_APP_*` 宏。

## 分层边界

- `User/`：所有自己写的代码，包括应用、服务、驱动、板级配置、HAL 实现、OS 适配和公共组件。
- `Ports/vendor/`：只放厂商依赖。`esp-idf/` 和 `tools/` 是指向本机安装目录的 Windows 目录联接，不复制 SDK。
- `Ports/Project/ESP-IDF/`：放置 ESP-IDF 构建入口、分区表和默认配置。
- `Ports/tools/`：只放 ESP32 专用编译、烧录脚本。
- OS 差异只放在 `User/06_os/osal/`：应用统一用 `osal_run()` 启动，主循环不写 `#if OSAL_USE_RTOS`。

每个项目只面向一种芯片，所以 `Ports/` 下不再按芯片名分层。换芯片时整体替换 `Ports/`，同时替换 `User/02_board/`、`User/04_hal/impl_*`、`User/06_os` 和原生驱动中的适配代码。

## 新建实际项目

1. 复制整个 `Template/` 到目标目录，并改成项目名，例如 `D:\Projects\MyProduct`。
2. 修改 `User/00_app/app_config.h`，适配实际开发板的参数和引脚。
3. 需要时把 `Ports/Project/ESP-IDF/CMakeLists.txt` 里的 `project(template)` 改成自己的项目名。
4. 用 VS Code 打开项目根目录，或用 `IDF_v5.5.6_Powershell` 打开项目目录后编译。

不要把新项目命名为 `ESP32`；芯片名只应出现在 `User/04_hal/impl_esp32` 这类适配目录和配置文件中。

## 编译和烧录

在项目根目录执行：

```powershell
. 'D:\Tool\Installed\Espressif\tools\Microsoft.v5.5.6.PowerShell_profile.ps1'
Set-Location 'D:\Projects\02_模板框架\Template_ESP32'

# 编译
& '.\Ports\tools\build.ps1'

# 烧录；把 COM3 换成实际串口，-Monitor 表示烧录后打开监视器
& '.\Ports\tools\flash.ps1' -Port COM3 -Monitor
```

也可以手动进入 ESP-IDF 工程目录：

```powershell
Set-Location '.\Ports\Project\ESP-IDF'
idf.py build
idf.py -p COM3 flash monitor
```

`IDF_v5.5.6_Powershell` 快捷方式只是打开已配置好 `IDF_PATH`、工具链和 Python 路径的 PowerShell，不是独立编译器。VS Code 的 ESP-IDF 插件通常会自己加载这套环境。

构建产物在 `Ports/Project/ESP-IDF/build/`，默认固件是 `template.bin`。`build.ps1`
编译成功后会清空并重建 `Ports/Project/ESP-IDF/Down/`，只放最终烧录需要的
`bootloader.bin`、`partition-table.bin` 和应用 `.bin`。

生成物约定：

- `build/` 是 ESP-IDF 的完整构建目录，包含 `.elf`、`.map`、中间文件和链接脚本；它必须保持 ESP-IDF 原生结构，不要手动拆成 `Objects/`、`Listings/`。
- `Down/` 是额外整理出来的烧录文件目录，习惯与 STM32 模板一致。
- `sdkconfig` 在第一次编译时由 `sdkconfig.defaults` 生成；模板只保留 `sdkconfig.defaults`。
- ESP32 不需要用户维护 `.sct` 文件，链接脚本由 ESP-IDF 在构建目录中自动生成。
- `build/`、`Down/`、`sdkconfig` 都是本机生成物，已被 `.gitignore` 忽略。

## VS Code

直接打开项目根目录 `D:\Projects\02_模板框架\Template_ESP32`。`.vscode/settings.json` 已把 CMake 源目录指向 `Ports/Project/ESP-IDF`。

如果 ESP-IDF 插件只识别含 `CMakeLists.txt` 的工程目录，也可以直接打开：

```text
D:\Projects\02_模板框架\Template_ESP32\Ports\Project\ESP-IDF
```

两种方式编译的是同一套 `User/` 代码。

更多说明见 [docs/README.md](docs/README.md)。
