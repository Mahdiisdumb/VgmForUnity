# UnityVGM cross-platform native plugin

This package converts the original Windows-only CMake wrapper into a source-built
native plugin. The C# API remains the same. `VGMPlayUnity` and all three libvgm
libraries are built from source for the selected target, then linked together.
This avoids shipping Windows DLL dependencies to Android or Apple platforms.

## Supported targets

| Unity target | Native output | Unity plugin location |
|---|---|---|
| Windows x64 | `VGMPlayUnity.dll` | `Assets/Plugins/x86_64/` |
| Windows ARM64 | `VGMPlayUnity.dll` | `Assets/Plugins/` (ARM64 plugin setting) |
| Android ARM64 | `libVGMPlayUnity.so` | `Assets/Plugins/Android/arm64-v8a/` |
| Android ARMv7 | `libVGMPlayUnity.so` | `Assets/Plugins/Android/armeabi-v7a/` |
| Android x86-64 | `libVGMPlayUnity.so` | `Assets/Plugins/Android/x86_64/` |
| Linux x64 | `libVGMPlayUnity.so` | `Assets/Plugins/x86_64/` |
| macOS Intel + Apple Silicon | `libVGMPlayUnity.dylib` | `Assets/Plugins/` |
| iOS device ARM64 | `libVGMPlayUnity.a` | `Assets/Plugins/iOS/` |
| WebGL | `libVGMPlayUnity.a` + `VGMWebAudio.jslib` | `Assets/Plugins/WebGL/` |

WebGL uses an Emscripten-compiled WebAssembly native plugin plus a Unity
`.jslib` bridge. The VGM decoder/player remains the same C++ libvgm code; the
JavaScript bridge only streams rendered stereo PCM into the browser's Web Audio
API. A normal `.dll` or `.so` cannot run in WebGL. Android ARM64 is the
recommended Android target. ARMv7 is included if you still need 32-bit support.

## Requirements

- CMake 3.20 or newer
- A C/C++ compiler for the target platform
- Windows: Visual Studio C++ workload and CMake
- Android: Android NDK with its CMake toolchain, and Ninja
- macOS/iOS: macOS and Xcode
- Linux: GCC or Clang and CMake
- WebGL: Emscripten SDK (emsdk), activated in the shell, plus CMake and Ninja

## Build

Run from this folder:

### Windows x64

```bat
build_windows.bat
```

### Windows ARM64

```bat
build_windows_arm64.bat
```

### Android

Set `ANDROID_NDK_HOME` to the installed NDK directory, then run:

```bat
build_android.bat
```

The script builds `arm64-v8a`, `armeabi-v7a`, and `x86_64` separately. Copy each output
into the matching Unity ABI folder shown above.

### Linux

```sh
./build_linux.sh
```

### WebGL

Install and activate the Emscripten SDK, then run `build_webgl.bat` from a
Windows command prompt (after running `emsdk_env.bat`), or `./build_webgl.sh`
from an activated Emscripten shell on macOS/Linux:

```sh
./build_webgl.sh
```

The script builds `libVGMPlayUnity.a` with Emscripten and copies it together
with `VGMWebAudio.jslib` into `Assets/Plugins/WebGL/` inside this package.
Copy those two files into the same folder in your Unity project. Also add
`VGMNative.cs`, `VGMTestPlayer.cs`, and `VGMWebGLAudio.cs` to your project's
scripts. The WebGL C# path uses `__Internal`; it does not attempt to load a DLL.

The browser may block audio until the visitor interacts with the page. The
bridge resumes its AudioContext on pointer, touch, or keyboard interaction.
For best results, call `Play()` from a UI button click rather than relying on
`playOnStart` for the first sound. The bridge uses ScriptProcessorNode for
compatibility with Unity's current WebGL integration; browser audio output is
stereo.

### macOS and iOS

Run on a Mac with Xcode:

```sh
./build_apple.sh
```

The iOS build is a static library. The C# declarations automatically use
`__Internal` on an actual iOS player build. The Editor continues to use the
host platform's native plugin.

## Unity import settings

1. Copy `VGMNative.cs` and `VGMTestPlayer.cs` into your Unity project's scripts.
2. Copy the native output into the plugin location in the table above.
3. Select each plugin in Unity and enable only its matching platform and CPU.
4. For Android, enable the ARM64 or ARMv7 CPU for the matching `.so`.
5. For iOS, enable iOS for the `.a` plugin. Do not enable it for the Editor.
6. For WebGL, place the `.a` and `.jslib` together under `Assets/Plugins/WebGL/`.
7. Build Android with IL2CPP and ARM64 (and ARMv7 only if you ship that ABI).

Do not put multiple ABI builds in the same folder with the same filename.
Unity selects the matching ABI-specific folder.

## Important limitations

- This is a native plugin, so each target needs its own compiled binary.
  The source is cross-platform; one binary is not.
- This does not guarantee every VGM file or every Unity audio backend works on
  every device. Test on real Android hardware, especially with the target
  device's sample rate and audio configuration.
- Native desktop/mobile playback uses `OnAudioFilterRead`. WebGL instead uses
  `VGMWebAudio.jslib` and the browser Web Audio API because the browser audio
  callback is not Unity's native audio thread. Avoid calling Play/Stop repeatedly
  from multiple threads.
- WebGL audio requires a user gesture in browsers that enforce autoplay policy.
  `playOnStart` may initialize the player while the AudioContext remains
  suspended until the first pointer, touch, or keyboard interaction.
- The library expects raw, uncompressed `Vgm ` files. `.vgz` is not supported
  by the current native loader.
- This package does not contain prebuilt Android/iOS binaries. Build them with
  the platform toolchains above.

## Native API

The C ABI remains unchanged: `VGM_Create`, `VGM_Load`, `VGM_Play`,
`VGM_Render`, `VGM_Stop`, `VGM_SeekSamples`, and `VGM_Destroy`.
