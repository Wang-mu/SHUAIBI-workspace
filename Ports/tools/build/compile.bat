@echo off
setlocal EnableExtensions

REM ============================================================
REM  ESP32 compile stage.
REM  The entry build.bat -> build.ps1 -> compile.bat.
REM  This is the middle stage between before_build and after_build.
REM ============================================================

if not defined PORTS_DIR (
  for %%I in ("%~dp0..\..") do set "PORTS_DIR=%%~fI"
)
set "PROJECT_DIR=%PORTS_DIR%\Project\ESP-IDF"

if not exist "%PROJECT_DIR%\CMakeLists.txt" (
  echo [compile] ERROR: CMakeLists.txt not found: %PROJECT_DIR%
  exit /b 1
)

pushd "%PROJECT_DIR%"
idf.py build
set "RC=%errorlevel%"
popd

exit /b %RC%
