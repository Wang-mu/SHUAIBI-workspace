# Template

这是一个按“代码 / 依赖”分离的 ESP32 项目模板。`Template` 是项目名，不按芯片命名。

## 目录结构

```text
Template/
├─ User/                           # 所有项目代码
│  ├─ 00_app/                      # main.c、业务入口、应用调度
│  ├─ 01_service/                  # 服务层（LED 自检、显示服务）
│  ├─ 02_board/                    # board.h（引脚映射占位）
│  ├─ 03_driver/                   # 外设驱动层（LED、LCD、通用显示/动画）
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

- 删除内容：`User/03_driver/` 下除 `led` 外的旧驱动（encoder、key、timer、uart、wifi_native）及对应业务代码。
- 保留 demo：`app.c` 只负责启动和调度 `service_selftest` 和 `service_display`；`service_selftest` 通过 LED 验证外设，`service_display` 负责屏幕显示业务。调用链固定为 `App -> Service -> Driver -> HAL`。
- 配置已分界：应用参数放在 `app_config.h`，服务周期放在对应服务的配置头文件，板级引脚映射放在 `02_board/board.h`。
- 恢复旧代码：驱动文件和外设业务都在 git 提交 `995907f` 里，需要时用 `git show 995907f:<文件路径>` 查看或 `git restore --source=995907f -- <路径>` 恢复。
- 点灯自检程序（临时定位板载 LED 引脚用）已归档到 `D:\Projects\_归档\点灯测试_GPIO扫描_20261212`。
- 板级引脚定义位于 `02_board/board.h`，HAL 适配层保持原样；换板时按“分层边界”一节替换对应适配目录即可。

## 通用显示与动画

显示子系统统一放在 `User/03_driver/lcd/`，内部再分职责：

- `lcd.c/.h`：面板控制器层，负责 SPI/GPIO、初始化表、显存窗口和 RGB565 字节序。
- `display.c/.h`：通用显示层，业务只操作 `image_t` 和 `display_draw_image_ex()`。
- `animation.c/.h`：帧动画播放器，业务操作 `animation_player_*()`。

屏幕业务放在 `User/01_service/service_display/`：当前负责初始化屏幕并显示 `User/07_components/image_assets/` 中内置的 8 种黑底青色胶囊风桌宠眼睛表情（普通、半睁、闭眼、开心、惊讶、生气、困倦、爱心），后续图片和动图业务接口也放在这里。图片作为纯静态资源放在组件层，不依赖 LCD 驱动；App 只调用 `service_display`，不直接接触显示驱动。

- 默认由 `service_display_process(now_ms)` 自动播放“眨眼过渡 + 表情展示”循环：普通眼保持 `SERVICE_DISPLAY_FRAME_MS`，半闭和闭眼过渡分别保持 `SERVICE_DISPLAY_BLINK_HALF_MS`、`SERVICE_DISPLAY_BLINK_CLOSED_MS`；把 `SERVICE_DISPLAY_AUTO_CYCLE` 设为 `0` 可关闭自动播放。
- 初始化时只清屏一次；后续表情图片完整覆盖同一显示区域，不再每帧整屏清屏，减少闪烁和刷屏时间。
- 要固定显示某个表情，调用 `service_display_show_eye_expression(SERVICE_DISPLAY_EYE_HAPPY)`（或对应枚举）；`service_display_eye_count()` 和 `service_display_eye_name()` 可用于查询表情列表。
- 表情图片使用与屏幕无关的 `image_t` 传给 `display_draw_image_ex()`，缩放和居中由通用显示层按屏幕尺寸处理，换分辨率时不需要修改表情图片文件。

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

## 分层边界

- `User/`：所有自己写的代码，包括应用、服务、驱动、板级配置、HAL 实现、OS 适配和公共组件。
- `Ports/vendor/`：只放厂商依赖。`esp-idf/` 和 `tools/` 是指向本机安装目录的 Windows 目录联接，不复制 SDK。
- `Ports/Project/ESP-IDF/`：只放 ESP-IDF 构建入口和 `sdkconfig.defaults`。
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
