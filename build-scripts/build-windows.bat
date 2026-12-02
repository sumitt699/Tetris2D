@echo off
setlocal
cd /d "%~dp0\.."
if not defined VCPKG_ROOT (
  echo VCPKG_ROOT is not set. Install vcpkg and set VCPKG_ROOT first.
  exit /b 1
)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE="%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows-static
if errorlevel 1 exit /b 1
cmake --build build --config Release
if errorlevel 1 exit /b 1
echo.
echo Built: build\Release\Tetris2D.exe
