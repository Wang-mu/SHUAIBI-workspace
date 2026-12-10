@echo off
setlocal EnableExtensions

REM ============================================================
REM  ESP32 flash entry point.
REM  Examples:
REM    flash.bat
REM    flash.bat COM4
REM    flash.bat COM4 -Monitor
REM ============================================================

set "TOOLS_DIR=%~dp0"
set "PS1=%TOOLS_DIR%flash.ps1"

if not exist "%PS1%" (
  echo [flash] ERROR: flash.ps1 not found: %PS1%
  exit /b 1
)

powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%PS1%" %*
set "RC=%errorlevel%"

if not "%RC%"=="0" (
  echo.
  echo [flash] FAILED with exit code %RC%
  pause
)

exit /b %RC%
