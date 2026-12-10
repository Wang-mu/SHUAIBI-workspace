# ESP32 厂商依赖

本目录只放厂商依赖，不放自己写的代码。

- `esp-idf/`：ESP-IDF SDK，指向本机 `D:\Tool\Installed\Espressif\v5.5.6\esp-idf`
- `tools/`：ESP-IDF 工具链、Python、CMake、Ninja、OpenOCD 等，指向本机
  `D:\Tool\Installed\Espressif\tools`

两个目录都是 Windows 目录联接（Junction），因此不会把约 0.57 GB 的 SDK
和整套工具链复制进每个项目。VS Code 的资源管理器里会显示为快捷方式。

把模板复制到别的位置或别的电脑后，如果链接失效，在本目录执行：

```powershell
& '.\create-vendor-link.ps1'
```

如果 SDK 或工具链装在别的位置，可以显式传入路径：

```powershell
& '.\create-vendor-link.ps1' `
    -IdfPath 'D:\Tool\Installed\Espressif\v5.5.6\esp-idf' `
    -ToolsPath 'D:\Tool\Installed\Espressif\tools'
```

`Project/ESP-IDF/` 才是编译入口，类似 STM32 模板里的 `Project/MDK-ARM/`。
