# VGMPlayUnity wrapper

This is a small C ABI wrapper around libvgm's `VGMPlayer`. libvgm handles VGM
parsing, chip emulation, and PCM rendering. The wrapper only manages lifetime
and converts libvgm's signed 32-bit stereo frames into Unity-friendly floats.

## Expected layout

Extract this `VGMPlayUnity` folder into the repository root, beside `libvgm`:

```text
vgmplay-libvgm/
  libvgm/
    build-unity/
      bin/Release/
        vgm-utils_Win64.dll
        vgm-utils_Win64.lib
        vgm-emu_Win64.dll
        vgm-emu_Win64.lib
        vgm-player_Win64.dll
        vgm-player_Win64.lib
  VGMPlayUnity/
    CMakeLists.txt
    VGMPlayUnity.h
    VGMPlayUnity.cpp
```

## Build (Developer Command Prompt for VS 18, x64)

From the repository root:

```bat
cmake -S VGMPlayUnity -B VGMPlayUnity\build -G "Visual Studio 18 2026" -A x64
cmake --build VGMPlayUnity\build --config Release --parallel
```

The wrapper and its three libvgm runtime dependencies will be copied to:

```text
VGMPlayUnity\build\Release\
```

Copy all four DLLs beside the Unity executable or into the Unity plugin folder.
For an Editor plugin, use `Assets/Plugins/x86_64/`.

## C API

- `VGM_Create(48000)` creates a player.
- `VGM_Load(handle, bytes, byteCount)` loads raw, uncompressed `.vgm` bytes.
- `VGM_Play(handle)` starts at the beginning.
- `VGM_Render(handle, floatBuffer, frameCount)` fills interleaved stereo floats.
- `VGM_SeekSamples(handle, frame)` seeks and starts playback if stopped.
- `VGM_Stop(handle)` stops playback.
- `VGM_Destroy(handle)` releases the player.

`frameCount` means stereo frames, not the number of individual float values.
The output buffer therefore needs `frameCount * 2` floats.

The float conversion divides signed 32-bit PCM by 2^31. If the resulting audio
level is unexpectedly quiet or hot for a particular chip mix, inspect the raw
sample range and adjust the conversion scale rather than changing libvgm's
emulation code.

Only raw `.vgm` is supported. `.vgz` is intentionally rejected.
