@echo off
setlocal EnableExtensions

REM Copy the final flash images into Project\ESP-IDF\Down.

for %%I in ("%~dp0..\..\..") do set "PORTS_DIR=%%~fI"
set "PROJECT_DIR=%PORTS_DIR%\Project\ESP-IDF"
set "BUILD_DIR=%PROJECT_DIR%\build"
set "DOWN_DIR=%PROJECT_DIR%\Down"

if not exist "%BUILD_DIR%" (
  echo [after_build] ERROR: build folder not found: %BUILD_DIR%
  exit /b 1
)

if not exist "%DOWN_DIR%" mkdir "%DOWN_DIR%" >nul 2>&1
del /q /f "%DOWN_DIR%\*.*" >nul 2>&1

if exist "%BUILD_DIR%\*.bin" (
  for %%F in ("%BUILD_DIR%\*.bin") do (
    copy /Y "%%~fF" "%DOWN_DIR%\" >nul
    if errorlevel 1 (
      echo [after_build] ERROR: copy %%~nxF failed
      exit /b 1
    )
    echo [after_build] copied %%~nxF
  )
)

if exist "%BUILD_DIR%\bootloader\bootloader.bin" (
  copy /Y "%BUILD_DIR%\bootloader\bootloader.bin" "%DOWN_DIR%\" >nul
  if errorlevel 1 (
    echo [after_build] ERROR: copy bootloader.bin failed
    exit /b 1
  )
  echo [after_build] copied bootloader.bin
)

if exist "%BUILD_DIR%\partition_table\partition-table.bin" (
  copy /Y "%BUILD_DIR%\partition_table\partition-table.bin" "%DOWN_DIR%\" >nul
  if errorlevel 1 (
    echo [after_build] ERROR: copy partition-table.bin failed
    exit /b 1
  )
  echo [after_build] copied partition-table.bin
)

if not exist "%DOWN_DIR%\*.bin" (
  echo [after_build] ERROR: no .bin file found under %BUILD_DIR%
  exit /b 1
)

echo [after_build] firmware is in %DOWN_DIR%
exit /b 0
