#!/usr/bin/env sh
set -eu
# macOS universal binary (Intel + Apple Silicon)
cmake -S VGMPlayUnity -B build/macos -G Xcode \
  -DCMAKE_OSX_ARCHITECTURES="x86_64;arm64" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build/macos --config Release --parallel

# iOS device static library. Run on macOS with Xcode installed.
cmake -S VGMPlayUnity -B build/ios -G Xcode \
  -DCMAKE_SYSTEM_NAME=iOS \
  -DCMAKE_OSX_ARCHITECTURES=arm64 \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build/ios --config Release --parallel

echo "macOS: build/macos/Release/libVGMPlayUnity.dylib"
echo "iOS:   build/ios/Release-iphoneos/libVGMPlayUnity.a"
