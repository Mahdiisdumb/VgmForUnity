@echo off
setlocal
where cmake >nul 2>nul || (echo CMake is required.& exit /b 1)
cmake -S VGMPlayUnity -B build\windows-arm64 -A ARM64
if errorlevel 1 exit /b %errorlevel%
cmake --build build\windows-arm64 --config Release --parallel
if errorlevel 1 exit /b %errorlevel%
echo Output: build\windows-arm64\Release\VGMPlayUnity.dll
