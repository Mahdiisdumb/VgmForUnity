using System;
using System.Runtime.InteropServices;

namespace VGMUnity
{
    public static class VGMNative
    {
#if UNITY_WEBGL && !UNITY_EDITOR
        private const string NativeLib = "__Internal";
#elif UNITY_ANDROID && !UNITY_EDITOR
        // Unity resolves "VGMPlayUnity" to libVGMPlayUnity.so under Assets/Plugins/Android/arm64-v8a/
        private const string NativeLib = "VGMPlayUnity";
#else
        // Windows ARM64 / Editor: VGMPlayUnity.dll
        private const string NativeLib = "VGMPlayUnity";
#endif

        public const string LibraryName = NativeLib;

        [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl, EntryPoint = "VGM_Init")]
        public static extern int Init(int sampleRate);

        [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl, EntryPoint = "VGM_LoadBuffer")]
        public static extern int LoadBuffer(byte[] data, int length);

        [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl, EntryPoint = "VGM_RenderFloat")]
        public static extern int RenderFloat([Out] float[] buffer, int frames, int channels);

        [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl, EntryPoint = "VGM_Shutdown")]
        public static extern void Shutdown();

        public static bool IsNativeAudioSupported
        {
            get
            {
#if UNITY_WEBGL && !UNITY_EDITOR
                // Flip to true only if VGMPlayUnity.a is actually linked into the WebGL build;
                // otherwise route playback through VGMWebGLAudio.
                return false;
#else
                return true;
#endif
            }
        }
    }
}