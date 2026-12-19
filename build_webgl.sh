#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"
cd "$ROOT"

if ! command -v emcmake >/dev/null 2>&1; then
    echo "Emscripten was not found. Install/activate the Emscripten SDK first." >&2
    exit 1
fi

BUILD_DIR="$ROOT/build/webgl"
PLUGIN_DIR="$ROOT/Assets/Plugins/WebGL"

emcmake cmake -S VGMPlayUnity -B "$BUILD_DIR" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_FLAGS_RELEASE="-O3 -DNDEBUG" \
    -DCMAKE_CXX_FLAGS_RELEASE="-O3 -DNDEBUG -fexceptions"

cmake --build "$BUILD_DIR" --parallel

mkdir -p "$PLUGIN_DIR"
# Unity imports one static native-plugin archive. CMake's normal static
# library target does not absorb its linked dependencies, so merge the wrapper
# and the three libvgm archives into one archive with Emscripten's archiver.
WRAPPER="$BUILD_DIR/libVGMPlayUnity.a"
PLAYER="$BUILD_DIR/libvgm/player/libvgm-player.a"
EMU="$BUILD_DIR/libvgm/emu/libvgm-emu.a"
UTILS="$BUILD_DIR/libvgm/utils/libvgm-utils.a"
for archive in "$WRAPPER" "$PLAYER" "$EMU" "$UTILS"; do
    if [[ ! -f "$archive" ]]; then
        echo "Required WebGL archive was not produced: $archive" >&2
        exit 1
    fi
done

MERGE_SCRIPT="$BUILD_DIR/merge-webgl.mri"
cat > "$MERGE_SCRIPT" <<EOF
CREATE $PLUGIN_DIR/libVGMPlayUnity.a
ADDLIB $WRAPPER
ADDLIB $PLAYER
ADDLIB $EMU
ADDLIB $UTILS
SAVE
END
EOF
emar -M < "$MERGE_SCRIPT"
cp VGMPlayUnity/WebGL/VGMWebAudio.jslib "$PLUGIN_DIR/VGMWebAudio.jslib"
echo "WebGL plugin installed in: $PLUGIN_DIR"
echo "Native archive and .jslib bridge copied to Assets/Plugins/WebGL/."
echo "Add VGMNative.cs, VGMTestPlayer.cs, and VGMWebGLAudio.cs to your Unity project's scripts."
