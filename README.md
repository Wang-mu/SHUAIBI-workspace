# Template

这是一个按“代码 / 依赖”分离的 ESP32 项目模板。`Template` 是项目名，不按芯片命名。

## 目录结构

```text
Template/
├─ User/                           # 所有项目代码
│  ├─ 00_app/                      # main.c、业务入口、应用调度
│  ├─ 01_service/                  # 服务层
│  ├─ 02_board/                    # board.h（引脚映射占位）
│  ├─ 03_driver/                   # 外设驱动层（空模板：目录保留，驱动模块已清空）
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

## 空模板说明

本工程已清理为**空工程模板**：分层框架全部保留（app / service / board / hal / system / osal / components / Ports），只删除了外设驱动模块。

- 删除内容：`User/03_driver/` 下六个驱动（encoder、key、led、timer、uart、wifi_native）及 `app.c` 里调用它们的外设业务代码。
- 保留骨架：`app.c` 只有启动流程和一个周期任务（初始化日志、注册并喂养看门狗、每秒打印心跳）。直接在 `app_init` / `app_task` 里加自己的业务即可。
- 配置已集中：应用参数与板级参数统一放在 `app_config.h`，已删除 `port_config.h`（原仅 `APP_TASK_STACK_SIZE` 生效，已并入）；`board.h` 保留为引脚映射占位。外设开关（WIFI / ENCODER / KEY 等）已移除。
- 恢复旧代码：驱动文件和外设业务都在 git 提交 `995907f` 里，需要时用 `git show 995907f:<文件路径>` 查看或 `git restore --source=995907f -- <路径>` 恢复。
- 点灯自检程序（临时定位板载 LED 引脚用）已归档到 `D:\Projects\_归档\点灯测试_GPIO扫描_20261212`。
- 板级引脚定义已并入 `app_config.h`，HAL 适配层保持原样；换板时按“分层边界”一节替换对应适配目录即可。

## 分层边界

- `User/`：所有自己写的代码，包括应用、服务、驱动、板级配置、HAL 实现、OS 适配和公共组件。
- `Ports/vendor/`：只放厂商依赖。`esp-idf/` 和 `tools/` 是指向本机安装目录的 Windows 目录联接，不复制 SDK。
- `Ports/Project/ESP-IDF/`：只放 ESP-IDF 构建入口和 `sdkconfig.defaults`。
- `Ports/tools/`：只放 ESP32 专用编译、烧录脚本。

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
