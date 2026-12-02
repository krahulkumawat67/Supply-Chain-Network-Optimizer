
@echo off
setlocal

set "PATH=C:\msys64\ucrt64\bin;%PATH%"
cd /d "%~dp0"

echo Building Supply Chain Network Optimizer...

g++ -std=c++17 -O2 server.cpp -o server.exe -lws2_32 -pthread

if errorlevel 1 (
    echo Build failed.
    pause
    exit /b 1
)

echo Build successful!
pause
