#pragma once

#include <cstdint>

#if defined(_WIN32)
#if defined(VGMPLAYUNITY_EXPORTS) || defined(VGM_EXPORTS)
#define VGM_API __declspec(dllexport)
#else
#define VGM_API __declspec(dllimport)
#endif
#elif defined(__GNUC__) || defined(__clang__)
#define VGM_API __attribute__((visibility("default")))
#else
#define VGM_API
#endif

typedef void* VGM_HANDLE;

enum VGMStatus : int32_t {
    VGM_OK = 0,
    VGM_ERROR_INVALID_ARGUMENT = -1,
    VGM_ERROR_MEMORY = -2,
    VGM_ERROR_LOADER = -3,
    VGM_ERROR_INTERNAL = -4,
    VGM_ERROR_INVALID_FILE = -5,
    VGM_ERROR_NOT_LOADED = -6
};

#ifdef __cplusplus
extern "C" {
#endif

    VGM_API VGM_HANDLE VGM_Create(uint32_t sampleRate);
    VGM_API void VGM_Destroy(VGM_HANDLE handle);
    VGM_API int32_t VGM_Load(VGM_HANDLE handle, const uint8_t* data, uint32_t size);
    VGM_API int32_t VGM_Play(VGM_HANDLE handle);

#ifdef __cplusplus
}
#endif