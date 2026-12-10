@echo off
setlocal
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0run-demo.ps1" -Clients 3
if errorlevel 1 (
    echo.
    echo Failed to start the chat room.
    pause
)
endlocal
