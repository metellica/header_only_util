@echo off

set SCRIPT_DIR=%~dp0
set CURRENT_DIR=%CD%

echo SCRIPT_DIR: %SCRIPT_DIR%
echo CURRENT_DIR: %CURRENT_DIR%

cd /d %SCRIPT_DIR%

if exist build (
    rmdir /S /Q build
)
if exist bin (
    rmdir /S /Q bin
)

if not exist build mkdir build

cd build

@REM cmake -G "Visual Studio 17 2022" -A x64 ..
cmake ..

cmake --build . --config Release

cd /d %CURRENT_DIR%
