# Template

这是一个按“代码 / 依赖”分离的 ESP32 项目模板。`Template` 是项目名，不按芯片命名。

## 目录结构

```text
Template/
├─ User/                           # 所有项目代码
│  ├─ 00_app/                      # main.c、业务入口、应用调度
│  ├─ 01_service/                  # 服务层
│  ├─ 02_board/                    # board.h、port_config.h
│  ├─ 03_driver/                   # 通用驱动和芯片原生驱动
│  │  ├─ encoder/
│  │  ├─ key/
│  │  ├─ led/
│  │  ├─ timer/
│  │  ├─ uart/
│  │  └─ wifi_native/              # ESP32 原生 WiFi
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

## 分层边界

- `User/`：所有自己写的代码，包括应用、服务、驱动、板级配置、HAL 实现、OS 适配和公共组件。
- `Ports/vendor/`：只放厂商依赖。`esp-idf/` 和 `tools/` 是指向本机安装目录的 Windows 目录联接，不复制 SDK。
- `Ports/Project/ESP-IDF/`：只放 ESP-IDF 构建入口和 `sdkconfig.defaults`。
- `Ports/tools/`：只放 ESP32 专用编译、烧录脚本。

每个项目只面向一种芯片，所以 `Ports/` 下不再按芯片名分层。换芯片时整体替换 `Ports/`，同时替换 `User/02_board/`、`User/04_hal/impl_*`、`User/06_os` 和原生驱动中的适配代码。

## 新建实际项目

1. 复制整个 `Template/` 到目标目录，并改成项目名，例如 `D:\Projects\MyProduct`。
2. 修改 `User/02_board/board.h` 和 `User/02_board/port_config.h`，适配实际开发板。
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
