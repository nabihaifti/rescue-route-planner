@echo off
cd /d "%~dp0"
g++ -std=c++17 -O2 backend\test.cpp -o test.exe
if errorlevel 1 (echo Build failed. & pause & exit /b)
test.exe
pause
