@echo off
title SkyBook Flight Reservation System
cd /d "%~dp0"
echo.
echo ==========================================
echo       SkyBook Flight Reservation System
echo ==========================================
echo.
where g++ >nul 2>nul
if errorlevel 1 (
  echo ERROR: g++ was not found.
  echo Install MSYS2 MinGW-w64 and add its mingw64\bin folder to PATH.
  echo Example: C:\msys64\mingw64\bin
  echo Then close and reopen this window and run run.bat again.
  pause
  exit /b 1
)
if not exist cpp\data mkdir cpp\data
echo Compiling C++ server...
g++ -std=c++17 -O2 cpp\src\main.cpp -o SkyBookServer.exe -lws2_32
if errorlevel 1 (
  echo.
  echo BUILD FAILED. Read the compiler errors above, then fix them before running.
  pause
  exit /b 1
)
echo.
echo Build successful.
echo Starting SkyBook at http://localhost:8080
echo Keep this window open while using the website.
echo Press Ctrl+C in this window to stop the server.
echo.
SkyBookServer.exe
pause
