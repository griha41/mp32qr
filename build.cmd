@echo off
setlocal

if exist build rmdir /s /q build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 exit /b 1

cmake --build build --config Release -j
if errorlevel 1 exit /b 1

echo.
echo Done with: build\Release\mp32qr.exe (or build\mp32qr.exe)
