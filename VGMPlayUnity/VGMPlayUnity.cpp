#include "VGMPlayUnity.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <mutex>
#include <new>
#include <vector>

#include "player/vgmplayer.hpp"
#include "player/playerbase.hpp"
#include "utils/MemoryLoader.h"
#include "utils/DataLoader.h"
#include "emu/Resampler.h"

namespace
{
    constexpr float INT32_TO_FLOAT = 1.0f / 2147483648.0f;

    struct VGMInstance
    {
        explicit VGMInstance(uint32_t rate)
            : sampleRate(rate), loader(nullptr), loaded(false)
        {
            renderBuffer.resize(8192);
            player.SetSampleRate(sampleRate);
        }

        ~VGMInstance()
        {
            std::lock_guard<std::mutex> lock(mutex);
            ReleaseLoadedFile();
        }

        void ReleaseLoadedFile()
        {
            if (player.GetState() & PLAYSTATE_PLAY)
                player.Stop();

            // UnloadFile also clears VGMPlayer's loader pointer if LoadFile
            // failed partway through before the loaded flag could be set.
            player.UnloadFile();
            loaded = false;

            if (loader != nullptr)
            {
                DataLoader_Deinit(loader);
                loader = nullptr;
            }

            sourceData.clear();
            renderBuffer.clear();
        }

        VGMPlayer player;
        DATA_LOADER* loader;
        std::vector<uint8_t> sourceData;
        std::vector<WAVE_32BS> renderBuffer;
        uint32_t sampleRate;
        bool loaded;
        std::mutex mutex;
    };

    VGMInstance* GetInstance(VGM_HANDLE handle)
    {
        return static_cast<VGMInstance*>(handle);
    }
}

VGM_HANDLE VGM_Create(uint32_t sampleRate)
{
    if (sampleRate < 8000 || sampleRate > 192000)
        return nullptr;

    try
    {
        return new VGMInstance(sampleRate);
    }
    catch (...)
    {
        return nullptr;
    }
}

void VGM_Destroy(VGM_HANDLE handle)
{
    delete GetInstance(handle);
}

int32_t VGM_Load(VGM_HANDLE handle, const uint8_t* data, uint32_t size)
{
    VGMInstance* instance = GetInstance(handle);
    if (instance == nullptr || data == nullptr || size == 0)
        return VGM_ERROR_INVALID_ARGUMENT;

    std::lock_guard<std::mutex> lock(instance->mutex);

    try
    {
        instance->ReleaseLoadedFile();
        instance->sourceData.assign(data, data + size);

        instance->loader = MemoryLoader_Init(instance->sourceData.data(), size);
        if (instance->loader == nullptr)
            return VGM_ERROR_MEMORY;

        /*
         * MemoryLoader_Init only creates the loader. DataLoader_Load opens it.
         * VGMPlayer::LoadFile then reads the complete file into DATA_LOADER's
         * owned buffer. Keep sourceData alive until loader teardown regardless.
         */
        if (DataLoader_Load(instance->loader) != 0)
        {
            instance->ReleaseLoadedFile();
            return VGM_ERROR_LOADER;
        }

        if (instance->player.SetSampleRate(instance->sampleRate) != 0)
        {
            instance->ReleaseLoadedFile();
            return VGM_ERROR_INTERNAL;
        }

        if (instance->player.LoadFile(instance->loader) != 0)
        {
            instance->ReleaseLoadedFile();
            return VGM_ERROR_INVALID_FILE;
        }

        instance->loaded = true;
        return VGM_OK;
    }
    catch (const std::bad_alloc&)
    {
        instance->ReleaseLoadedFile();
        return VGM_ERROR_MEMORY;
    }
    catch (...)
    {
        instance->ReleaseLoadedFile();
        return VGM_ERROR_INTERNAL;
    }
}

int32_t VGM_Play(VGM_HANDLE handle)
{
    VGMInstance* instance = GetInstance(handle);
    if (instance == nullptr)
        return VGM_ERROR_INVALID_ARGUMENT;

    std::lock_guard<std::mutex> lock(instance->mutex);

    if (!instance->loaded)
        return VGM_ERROR_NOT_LOADED;

    const uint8_t state = instance->player.GetState();
    if ((state & PLAYSTATE_PLAY) && !(state & PLAYSTATE_END))
        return VGM_OK;

    if (state & PLAYSTATE_PLAY)
        instance->player.Stop();

    return instance->player.Start() == 0 ? VGM_OK : VGM_ERROR_INTERNAL;
}

int32_t VGM_Stop(VGM_HANDLE handle)
{
    VGMInstance* instance = GetInstance(handle);
    if (instance == nullptr)
        return VGM_ERROR_INVALID_ARGUMENT;

    std::lock_guard<std::mutex> lock(instance->mutex);

    if (!instance->loaded)
        return VGM_ERROR_NOT_LOADED;

    if (instance->player.GetState() & PLAYSTATE_PLAY)
        return instance->player.Stop() == 0 ? VGM_OK : VGM_ERROR_INTERNAL;

    return VGM_OK;
}

uint32_t VGM_Render(VGM_HANDLE handle, float* output, uint32_t frameCount)
{
    VGMInstance* instance = GetInstance(handle);
    if (instance == nullptr || output == nullptr)
        return 0;

    const size_t outputSamples = static_cast<size_t>(frameCount) * 2;
    std::fill(output, output + outputSamples, 0.0f);

    if (frameCount == 0)
        return 0;

    std::lock_guard<std::mutex> lock(instance->mutex);

    if (!instance->loaded)
        return 0;

    const uint8_t state = instance->player.GetState();
    if (!(state & PLAYSTATE_PLAY) || (state & PLAYSTATE_END))
        return 0;

    try
    {
        if (instance->renderBuffer.size() < frameCount)
            instance->renderBuffer.resize(frameCount);

        std::fill(
            instance->renderBuffer.begin(),
            instance->renderBuffer.begin() + frameCount,
            WAVE_32BS{ 0, 0 }
        );

        const uint32_t rendered = instance->player.Render(
            frameCount,
            instance->renderBuffer.data()
        );

        for (uint32_t i = 0; i < rendered; ++i)
        {
            output[i * 2] = static_cast<float>(instance->renderBuffer[i].L) * INT32_TO_FLOAT;
            output[i * 2 + 1] = static_cast<float>(instance->renderBuffer[i].R) * INT32_TO_FLOAT;
        }

        return rendered;
    }
    catch (...)
    {
        std::fill(output, output + outputSamples, 0.0f);
        return 0;
    }
}

int32_t VGM_SeekSamples(VGM_HANDLE handle, uint32_t samplePosition)
{
    VGMInstance* instance = GetInstance(handle);
    if (instance == nullptr)
        return VGM_ERROR_INVALID_ARGUMENT;

    std::lock_guard<std::mutex> lock(instance->mutex);

    if (!instance->loaded)
        return VGM_ERROR_NOT_LOADED;

    uint8_t state = instance->player.GetState();
    if ((state & PLAYSTATE_PLAY) && (state & PLAYSTATE_END))
    {
        instance->player.Stop();
        state = instance->player.GetState();
    }

    if (!(state & PLAYSTATE_PLAY))
    {
        if (instance->player.Start() != 0)
            return VGM_ERROR_INTERNAL;
    }

    return instance->player.Seek(PLAYPOS_SAMPLE, samplePosition) == 0
        ? VGM_OK
        : VGM_ERROR_INTERNAL;
}

uint32_t VGM_GetState(VGM_HANDLE handle)
{
    VGMInstance* instance = GetInstance(handle);
    if (instance == nullptr)
        return 0;

    std::lock_guard<std::mutex> lock(instance->mutex);
    return instance->player.GetState();
}

uint32_t VGM_GetSampleRate(VGM_HANDLE handle)
{
    VGMInstance* instance = GetInstance(handle);
    if (instance == nullptr)
        return 0;

    return instance->sampleRate;
}

uint32_t VGM_GetPositionSamples(VGM_HANDLE handle)
{
    VGMInstance* instance = GetInstance(handle);
    if (instance == nullptr)
        return 0;

    std::lock_guard<std::mutex> lock(instance->mutex);
    if (!instance->loaded)
        return 0;

    return instance->player.GetCurPos(PLAYPOS_SAMPLE);
}
