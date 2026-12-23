@echo off
setlocal
python "%~dp0generate_vscode.py" "%~dp0..\..\..\.." "%~dp0..\..\..\Project\ESP-IDF\build"
if errorlevel 1 echo [vscode] WARNING: IntelliSense update failed. Firmware build succeeded.
exit /b 0
