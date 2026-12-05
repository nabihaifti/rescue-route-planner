@echo off
cd /d "%~dp0"
where g++ >nul 2>nul || (echo g++ was not found. See GUIDE.md & pause & exit /b)
echo Building, this takes a little while...
g++ -std=c++17 -O2 -D_WIN32_WINNT=0x0A00 backend\server.cpp -o server.exe -lws2_32 -static
if errorlevel 1 (echo Build failed. & pause)
