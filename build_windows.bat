@echo off
setlocal
where cmake >nul 2>nul || (echo CMake is required.& exit /b 1)
if exist build\windows-arm64 rmdir /s /q build\windows-arm64
if exist build\windows-x64 rmdir /s /q build\windows-x64
cmake -S . -B build\windows-x64 -A x64
if errorlevel 1 exit /b %errorlevel%
cmake --build build\windows-x64 --config Release --parallel
if errorlevel 1 exit /b %errorlevel%
echo Output: build\windows-x64\Release\VGMPlayUnity.dll