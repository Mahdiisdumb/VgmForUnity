@echo off
setlocal
cd /d "%~dp0"

where emcmake >nul 2>nul
if errorlevel 1 (
    echo Emscripten was not found in PATH.
    echo Run emsdk_env.bat from your Emscripten SDK, then rerun this script.
    exit /b 1
)
where emar >nul 2>nul
if errorlevel 1 (
    echo Emscripten archiver emar was not found in PATH.
    exit /b 1
)

set "BUILD_DIR=%CD%\build\webgl"
set "PLUGIN_DIR=%CD%\Assets\Plugins\WebGL"

call emcmake cmake -S VGMPlayUnity -B "%BUILD_DIR%" -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_C_FLAGS_RELEASE=-O3 -DNDEBUG" "-DCMAKE_CXX_FLAGS_RELEASE=-O3 -DNDEBUG -fexceptions"
if errorlevel 1 exit /b %errorlevel%

cmake --build "%BUILD_DIR%" --parallel
if errorlevel 1 exit /b %errorlevel%

set "WRAPPER=%BUILD_DIR%\libVGMPlayUnity.a"
set "PLAYER=%BUILD_DIR%\libvgm\player\libvgm-player.a"
set "EMU=%BUILD_DIR%\libvgm\emu\libvgm-emu.a"
set "UTILS=%BUILD_DIR%\libvgm\utils\libvgm-utils.a"
for %%F in ("%WRAPPER%" "%PLAYER%" "%EMU%" "%UTILS%") do (
    if not exist "%%~F" (
        echo Required WebGL archive was not produced: %%~F
        exit /b 1
    )
)

if not exist "%PLUGIN_DIR%" mkdir "%PLUGIN_DIR%"
(
    echo CREATE "%PLUGIN_DIR%\libVGMPlayUnity.a"
    echo ADDLIB "%WRAPPER%"
    echo ADDLIB "%PLAYER%"
    echo ADDLIB "%EMU%"
    echo ADDLIB "%UTILS%"
    echo SAVE
    echo END
) > "%BUILD_DIR%\merge-webgl.mri"
emar -M < "%BUILD_DIR%\merge-webgl.mri"
if errorlevel 1 exit /b %errorlevel%

copy /Y "VGMPlayUnity\WebGL\VGMWebAudio.jslib" "%PLUGIN_DIR%\VGMWebAudio.jslib" >nul
if errorlevel 1 exit /b %errorlevel%

echo.
echo WebGL plugin installed in "%PLUGIN_DIR%".
echo Add VGMNative.cs, VGMTestPlayer.cs, and VGMWebGLAudio.cs to your Unity project scripts.
