@echo off
setlocal enabledelayedexpansion
if exist build rmdir /s /q build
set "GEN="
set "EXTRA="
where ninja >nul 2>&1
if not errorlevel 1 set "GEN=-G Ninja"
:: 1. Если пользователь уже запустил из Developer Command Prompt / окружение MSVC загружено
where cl >nul 2>&1
if not errorlevel 1 (
    if not defined GEN set "GEN=-G "NMake Makefiles""
    goto :build
)
:: 2. Поиск vswhere.exe через стандартные переменные и любой диск без хардкода пути установки VS
set "VSWHERE="
if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not defined VSWHERE if exist "%ProgramFiles%\Microsoft Visual Studio\Installer\vswhere.exe" set "VSWHERE=%ProgramFiles%\Microsoft Visual Studio\Installer\vswhere.exe"
if not defined VSWHERE (
    for /f "delims=" %%w in ('where vswhere 2^>nul') do set "VSWHERE=%%w"
)
if defined VSWHERE (
    for /f "usebackq tokens=*" %%i in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath 2^>nul`) do (
        if exist "%%i\VC\Auxiliary\Build\vcvars64.bat" (
            call "%%i\VC\Auxiliary\Build\vcvars64.bat" >nul
            if not defined GEN set "GEN=-G "NMake Makefiles""
            goto :build
        )
    )
)
:: 3. Поиск Clang (LLVM) в PATH
where clang++ >nul 2>&1
if not errorlevel 1 (
    if not defined GEN (
        where mingw32-make >nul 2>&1
        if not errorlevel 1 set "GEN=-G "MinGW Makefiles""
    )
    set "EXTRA=-DCMAKE_CXX_COMPILER=clang++"
    goto :build
)
:: 4. Поиск MinGW / MSYS2 g++ в PATH
where g++ >nul 2>&1
if not errorlevel 1 (
    if not defined GEN set "GEN=-G "MinGW Makefiles""
    set "EXTRA=-DCMAKE_CXX_COMPILER=g++"
    goto :build
)
echo [ERROR] No C++ compiler found in PATH or Visual Studio Installer.
echo Run from Developer Command Prompt for VS or add MinGW/Clang to PATH.
exit /b 1
:build
cmake -S . -B build !GEN! -DCMAKE_BUILD_TYPE=Release !EXTRA!
if errorlevel 1 exit /b 1
cmake --build build --config Release -j
if errorlevel 1 exit /b 1
echo Done with: build\Release\mp32qr.exe (or build\mp32qr.exe)
