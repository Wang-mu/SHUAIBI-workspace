# ESP32 工具脚本

## 入口

- `build.bat`：编译入口。双击、cmd、PowerShell、VS Code 任务都可以调用。
- `flash.bat`：烧录入口。`flash.bat COM4`，加 `-Monitor` 烧完打开串口监视器。

`build.ps1` 和 `flash.ps1` 负责加载 ESP-IDF 5.5.6 环境；普通 cmd 里没有
`idf.py`，所以入口 bat 会先调用它们。

## 编译流程

```text
build.bat
  -> build.ps1                 加载 ESP-IDF 环境
     -> build\run_phase.bat before_build
        -> before_build\*.bat  按文件名顺序执行
     -> build\compile.bat      编译中阶段，执行 idf.py build
     -> build\run_phase.bat after_build
        -> after_build\*.bat   按文件名顺序执行
```

任何一步返回非 0，整次编译立即失败，退出码会传回 `build.bat`。
`before_build` 和 `after_build` 中每个步骤的输出同时显示在控制台，并写入
`build\logs\<阶段>.log`。`compile.bat` 的编译输出直接显示在终端/VS Code 中。

三个阶段分别是：

- `before_build`：编译前检查、生成版本号、准备资源等。
- `compile.bat`：真正调用 `idf.py build` 的编译中阶段。
- `after_build`：复制固件、生成校验文件、打包等收尾工作。

对于同类 ESP-IDF 工程，主要替换 `compile.bat` 即可；换到 STM32/Keil 这类
完全不同的工具链时，`build.ps1` 和入口加载方式也需要一起替换，但
`before_build -> compile -> after_build` 的组织方式可以保持不变。

## 添加步骤

只需要往对应文件夹里丢 `.bat`，不用改入口脚本：

- 编译前：`build\before_build\`
- 编译后：`build\after_build\`

规则：

- 按文件名排序执行，建议用 `01_`、`02_` 这样的前缀。
- 步骤 bat 里可以直接使用 `%PROJECT_DIR%`、`%TOOLS_DIR%`、`%PORTS_DIR%`。
- 环境里已经有 `idf.py`、`esptool.py`、`cmake`、`ninja` 和交叉编译器。
- 返回非 0 会中止后续步骤，并让编译失败。

当前 `after_build\01_copy_download.bat` 负责把最终固件复制到
`Ports\Project\ESP-IDF\Down\`，替代原来写死在 `build.ps1` 里的复制逻辑。

## VS Code 自动配置

在仓库根目录打开 VS Code，按 `Ctrl+Shift+B` 或运行 `Ports\tools\build.bat`。
编译成功后，`after_build\02_vscode.bat` 调用同目录的 `generate_vscode.py`，
从 ESP-IDF 的 `project_description.json` 读取编译器，从 `compile_commands.json`
读取编译参数，生成本机的 `.vscode/c_cpp_properties.json`。C/C++ 扩展按源文件
使用编译数据库，独立打开的头文件可回退到首个 User C 文件的头文件路径和宏。

生成文件由 Git 忽略，换电脑或换工具链后重新编译即可。脚本仅更新带有生成标记
的单配置文件。要手动维护该文件，先修改配置的 `name`。生成失败只打印警告，
不会改变固件编译结果。直接运行 `idf.py build` 不执行 BAT 后处理步骤。

## 为什么没有 before_compile（每个源文件编译前）

STM32 用 Keil 时可以挂“每个源文件编译前”的 User 命令；ESP32 用
CMake/Ninja，`idf.py build` 是一次整体构建，没有等价的、稳定的单文件钩子。
模板提供的是整次编译的 `before_build` -> `compile.bat` -> `after_build`
三个阶段，避免为了一个钩子拖慢每个源文件的编译。确实需要单文件钩子时，
只能用 CMake 的 `CMAKE_C_COMPILER_LAUNCHER` 包一层，这属于高级用法，
默认不启用。

## 和 STM32 模板的关系

思路相同：一个入口按阶段调用多个步骤 bat。区别是 STM32 的
`RunSilent.vbs` / `RunCommand.vbs` 是给 Keil 的 User 命令用的；ESP32 没有
Keil，所以入口改成 `build.bat`，环境由 `build.ps1` 加载。

## 产物

- `Ports\Project\ESP-IDF\build\`：ESP-IDF 完整中间目录，保持原样。
- `Ports\Project\ESP-IDF\Down\`：只放可直接烧录的
  `*.bin`、`bootloader.bin`、`partition-table.bin`。

ESP32 不需要 `.sct` 文件。`.elf`、`.map` 和链接脚本由 ESP-IDF 在
`build\` 下自动生成。
