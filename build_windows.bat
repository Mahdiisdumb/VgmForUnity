@echo off
setlocal
where cmake >nul 2>nul || (echo CMake is required.& exit /b 1)
cmake -S VGMPlayUnity -B build\windows-x64 -A x64
if errorlevel 1 exit /b %errorlevel%
cmake --build build\windows-x64 --config Release --parallel
if errorlevel 1 exit /b %errorlevel%
echo Output: build\windows-x64\Release\VGMPlayUnity.dll
