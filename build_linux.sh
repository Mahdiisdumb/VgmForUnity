#!/usr/bin/env sh
set -eu
cmake -S VGMPlayUnity -B build/linux -DCMAKE_BUILD_TYPE=Release
cmake --build build/linux --parallel
echo "Output: build/linux/libVGMPlayUnity.so"
