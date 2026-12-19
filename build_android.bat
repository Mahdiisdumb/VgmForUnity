@echo off
setlocal

set "ANDROID_NDK=C:\Program Files\Unity\Hub\Editor\6000.7.1f1\Editor\Data\PlaybackEngines\AndroidPlayer\NDK"

if not exist "%ANDROID_NDK%\build\cmake\android.toolchain.cmake" (
    echo ERROR: Android NDK not found at:
    echo %ANDROID_NDK%
    pause
    exit /b 1
)

cmake -S . -B build/android-arm64 ^
    -G Ninja ^
    -DCMAKE_TOOLCHAIN_FILE="%ANDROID_NDK%\build\cmake\android.toolchain.cmake" ^
    -DANDROID_ABI=arm64-v8a ^
    -DANDROID_PLATFORM=android-24 ^
    -DCMAKE_ANDROID_STL_TYPE=c++_shared ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON ^
    -DCMAKE_SHARED_LINKER_FLAGS="-Wl,-z,max-page-size=16384"

if errorlevel 1 exit /b 1

cmake --build build/android-arm64 --config Release

if errorlevel 1 exit /b 1

echo Android ARM64 build complete.
pause
