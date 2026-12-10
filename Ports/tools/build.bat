@echo off
setlocal EnableExtensions

REM ============================================================
REM  ESP32 build entry point.
REM  Loads ESP-IDF through build.ps1, then runs:
REM    before_build steps -> idf.py build -> after_build steps
REM ============================================================

set "TOOLS_DIR=%~dp0"
set "PS1=%TOOLS_DIR%build.ps1"

if not exist "%PS1%" (
  echo [build] ERROR: build.ps1 not found: %PS1%
  exit /b 1
)

powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%PS1%" %*
set "RC=%errorlevel%"

if not "%RC%"=="0" (
  echo.
  echo [build] FAILED with exit code %RC%
  echo [build] step logs: "%TOOLS_DIR%build\logs"
  pause
)

exit /b %RC%
