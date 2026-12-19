# VGMPlayUnity native plugin

This directory contains the cross-platform C++ libvgm wrapper and Unity C# player.
See `../README_CROSS_PLATFORM.md` for platform build instructions.

For WebGL, build with `../build_webgl.sh`. The output is a static Emscripten
archive plus `WebGL/VGMWebAudio.jslib`. Place both in `Assets/Plugins/WebGL/`.
The `.jslib` bridge sends native VGM stereo PCM to the browser Web Audio API;
`VGMWebGLAudio.cs` is the managed entry point. WebGL audio can remain suspended
until a browser-approved user gesture occurs.
