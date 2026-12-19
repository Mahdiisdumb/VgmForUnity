#pragma once

#include <stdint.h>

#ifdef _WIN32
    #ifdef VGMPLAYUNITY_EXPORTS
        #define VGM_API __declspec(dllexport)
    #else
        #define VGM_API __declspec(dllimport)
    #endif
#elif defined(__GNUC__) || defined(__clang__)
    #define VGM_API __attribute__((visibility("default")))
#else
    #define VGM_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef void* VGM_HANDLE;

enum VGM_RESULT
{
    VGM_OK = 0,
    VGM_ERROR_INVALID_ARGUMENT = -1,
    VGM_ERROR_MEMORY = -2,
    VGM_ERROR_LOADER = -3,
    VGM_ERROR_INVALID_FILE = -4,
    VGM_ERROR_NOT_LOADED = -5,
    VGM_ERROR_NOT_PLAYING = -6,
    VGM_ERROR_INTERNAL = -7
};

/* Creates one player instance. sampleRate is normally 44100 or 48000. */
VGM_API VGM_HANDLE VGM_Create(uint32_t sampleRate);

/* Stops playback and releases all resources owned by this instance. */
VGM_API void VGM_Destroy(VGM_HANDLE handle);

/* Loads an uncompressed .vgm file from memory. The input is copied internally. */
VGM_API int32_t VGM_Load(VGM_HANDLE handle, const uint8_t* data, uint32_t size);

/* Starts playback from the beginning. */
VGM_API int32_t VGM_Play(VGM_HANDLE handle);

/* Stops playback. Calling VGM_Play again restarts from the beginning. */
VGM_API int32_t VGM_Stop(VGM_HANDLE handle);

/*
 * Renders up to frameCount stereo PCM frames into interleaved float output:
 * L0, R0, L1, R1, ...
 * Output is normalized from signed 32-bit PCM to approximately [-1.0, 1.0).
 * Returns the number of frames actually rendered. Any unused output frames
 * are cleared to silence.
 */
VGM_API uint32_t VGM_Render(VGM_HANDLE handle, float* output, uint32_t frameCount);

/* Seeks to a sample/frame position and starts playback if currently stopped. */
VGM_API int32_t VGM_SeekSamples(VGM_HANDLE handle, uint32_t samplePosition);

/* Returns libvgm PLAYSTATE_* flags, or 0 for an invalid handle. */
VGM_API uint32_t VGM_GetState(VGM_HANDLE handle);

/* Returns the configured output sample rate, or 0 for an invalid handle. */
VGM_API uint32_t VGM_GetSampleRate(VGM_HANDLE handle);

/* Returns the current playback position in PCM frames, or 0 if invalid. */
VGM_API uint32_t VGM_GetPositionSamples(VGM_HANDLE handle);

#ifdef __cplusplus
}
#endif
