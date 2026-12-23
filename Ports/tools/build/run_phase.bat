@echo off
setlocal EnableExtensions EnableDelayedExpansion

REM ============================================================
REM  Run every *.bat in one build phase folder, in name order.
REM  Any non-zero exit code stops the phase and fails the build.
REM
REM  Usage:
REM    run_phase.bat before_build
REM    run_phase.bat after_build
REM ============================================================

if "%~1"=="" (
  echo [phase] ERROR: phase name is required.
  exit /b 2
)

set "PHASE=%~1"
set "BUILD_DIR=%~dp0"
set "PHASE_DIR=%BUILD_DIR%%PHASE%"
set "LOG_DIR=%BUILD_DIR%logs"
set "LOG=%LOG_DIR%\%PHASE%.log"
set "STEPLOG=%LOG_DIR%\_step.log"

for %%I in ("%BUILD_DIR%..") do set "TOOLS_DIR=%%~fI"
for %%I in ("%BUILD_DIR%..\..") do set "PORTS_DIR=%%~fI"
for %%I in ("%PORTS_DIR%\Project\ESP-IDF") do set "PROJECT_DIR=%%~fI"

if not exist "%LOG_DIR%" mkdir "%LOG_DIR%" >nul 2>&1

if not exist "%PHASE_DIR%" (
  echo [phase] %PHASE%: no folder, skipped.
  exit /b 0
)

if not exist "%PHASE_DIR%\*.bat" (
  echo [phase] %PHASE%: no .bat steps, skipped.
  exit /b 0
)

echo [phase] %PHASE% start %DATE% %TIME% > "%LOG%"
echo [phase] %PHASE%: running steps from "%PHASE_DIR%"

for /f "delims=" %%F in ('dir /b /on "%PHASE_DIR%\*.bat" 2^>nul') do (
  echo [phase] %PHASE%: %%F
  call "%PHASE_DIR%\%%F" > "%STEPLOG%" 2>&1
  set "RC=!errorlevel!"
  type "%STEPLOG%"
  type "%STEPLOG%" >> "%LOG%"
  if not "!RC!"=="0" (
    echo [phase] %PHASE%: %%F FAILED ^(exit !RC!^)
    echo [phase] %PHASE%: %%F FAILED ^(exit !RC!^)>> "%LOG%"
    exit /b !RC!
  )
)

echo [phase] %PHASE% done %DATE% %TIME% >> "%LOG%"
echo [phase] %PHASE%: done.
exit /b 0
