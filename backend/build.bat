@echo off
g++ -std=c++14 -O2 -pthread server.cpp -o server.exe
if errorlevel 1 (echo Build failed. & pause & exit /b 1)
echo Build successful.
pause
