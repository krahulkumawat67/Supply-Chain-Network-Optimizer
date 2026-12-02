@echo off
cd /d %~dp0
if not exist server.exe call build.bat
server.exe
pause
