@echo off
setlocal EnableExtensions

if not defined PROJECT_DIR (
  echo [before_build] ERROR: PROJECT_DIR is not set.
  exit /b 1
)

if not exist "%PROJECT_DIR%\CMakeLists.txt" (
  echo [before_build] ERROR: CMakeLists.txt not found: %PROJECT_DIR%
  exit /b 1
)

echo [before_build] project: %PROJECT_DIR%
exit /b 0
