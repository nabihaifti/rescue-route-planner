@echo off
cd /d "%~dp0"
if not exist server.exe call build.bat
if not exist server.exe exit /b
start "" http://localhost:8080
server.exe
pause
