using System;
using System.Runtime.InteropServices;

/// <summary>
/// Browser audio output for the WebGL build. The VGM decoder remains native
/// WebAssembly; this bridge only transfers rendered stereo PCM into Web Audio.
/// </summary>
public static class VGMWebGLAudio
{
#if UNITY_WEBGL && !UNITY_EDITOR
    [DllImport("__Internal", CallingConvention = CallingConvention.Cdecl, EntryPoint = "VGMWebAudio_Init")]
    private static extern int NativeInit(int requestedSampleRate);

    [DllImport("__Internal", CallingConvention = CallingConvention.Cdecl, EntryPoint = "VGMWebAudio_Start")]
    private static extern int NativeStart(IntPtr player, float gain);

    [DllImport("__Internal", CallingConvention = CallingConvention.Cdecl, EntryPoint = "VGMWebAudio_Stop")]
    private static extern void NativeStop();
#endif

    public static int Init(int requestedSampleRate)
    {
#if UNITY_WEBGL && !UNITY_EDITOR
        return NativeInit(requestedSampleRate);
#else
        return requestedSampleRate;
#endif
    }

    public static int Start(IntPtr player, float gain)
    {
#if UNITY_WEBGL && !UNITY_EDITOR
        return NativeStart(player, gain);
#else
        return 1;
#endif
    }

    public static void Stop()
    {
#if UNITY_WEBGL && !UNITY_EDITOR
        NativeStop();
#endif
    }
}
