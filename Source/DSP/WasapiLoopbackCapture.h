#pragma once

#include <juce_core/juce_core.h>
#include <functional>
#include <vector>
#include <cmath>
#include <algorithm>

#if JUCE_WINDOWS
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
    #include <mmdeviceapi.h>
    #include <audioclient.h>
    #include <mmreg.h>
#endif

namespace detector
{

/**
 * Captures Windows System Audio (YouTube, Spotify, Browser, etc.) via WASAPI Loopback
 * when running as Standalone DETECTOR.exe so external music is detected automatically.
 */
class WasapiLoopbackCapture : private juce::Thread
{
public:
    using AudioCallback = std::function<void(const float* mono, int numSamples, float rmsDbL, float rmsDbR, double sampleRate)>;

    WasapiLoopbackCapture() : juce::Thread("DETECTOR_WASAPI_Loopback") {}
    ~WasapiLoopbackCapture() override { stopCapture(); }

    void startCapture(AudioCallback cb)
    {
        callback = std::move(cb);
#if JUCE_WINDOWS
        if (!isThreadRunning())
            startThread(juce::Thread::Priority::normal);
#endif
    }

    void stopCapture()
    {
#if JUCE_WINDOWS
        signalThreadShouldExit();
        stopThread(1500);
#endif
    }

private:
    AudioCallback callback;

    void run() override
    {
#if JUCE_WINDOWS
        const HRESULT hrCom = CoInitializeEx(nullptr, COINIT_MULTITHREADED);

        IMMDeviceEnumerator* enumerator = nullptr;
        IMMDevice* device = nullptr;
        IAudioClient* audioClient = nullptr;
        IAudioCaptureClient* captureClient = nullptr;
        WAVEFORMATEX* pwfx = nullptr;

        auto cleanup = [&]()
        {
            if (audioClient != nullptr) audioClient->Stop();
            if (captureClient != nullptr) { captureClient->Release(); captureClient = nullptr; }
            if (audioClient != nullptr) { audioClient->Release(); audioClient = nullptr; }
            if (device != nullptr) { device->Release(); device = nullptr; }
            if (enumerator != nullptr) { enumerator->Release(); enumerator = nullptr; }
            if (pwfx != nullptr) { CoTaskMemFree(pwfx); pwfx = nullptr; }
            if (SUCCEEDED(hrCom)) CoUninitialize();
        };

        if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                                    __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&enumerator)))
            || enumerator == nullptr)
        {
            cleanup();
            return;
        }

        if (FAILED(enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &device)) || device == nullptr)
        {
            cleanup();
            return;
        }

        if (FAILED(device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr,
                                    reinterpret_cast<void**>(&audioClient)))
            || audioClient == nullptr)
        {
            cleanup();
            return;
        }

        if (FAILED(audioClient->GetMixFormat(&pwfx)) || pwfx == nullptr)
        {
            cleanup();
            return;
        }

        if (FAILED(audioClient->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK,
                                           10000000, 0, pwfx, nullptr)))
        {
            cleanup();
            return;
        }

        if (FAILED(audioClient->GetService(__uuidof(IAudioCaptureClient),
                                           reinterpret_cast<void**>(&captureClient)))
            || captureClient == nullptr)
        {
            cleanup();
            return;
        }

        if (FAILED(audioClient->Start()))
        {
            cleanup();
            return;
        }

        const int numCh = static_cast<int>(pwfx->nChannels);
        const double sr = static_cast<double>(pwfx->nSamplesPerSec);
        bool isFloat = (pwfx->wFormatTag == WAVE_FORMAT_IEEE_FLOAT);
        if (pwfx->wFormatTag == WAVE_FORMAT_EXTENSIBLE && pwfx->cbSize >= 22)
        {
            const auto* ext = reinterpret_cast<const WAVEFORMATEXTENSIBLE*>(pwfx);
            isFloat = (ext->SubFormat == KSDATAFORMAT_SUBTYPE_IEEE_FLOAT);
        }

        std::vector<float> monoBuf;
        monoBuf.reserve(4096);
        int emptyWaits = 0;

        while (!threadShouldExit())
        {
            UINT32 packetLength = 0;
            if (FAILED(captureClient->GetNextPacketSize(&packetLength)))
                break;

            if (packetLength == 0)
            {
                wait(10);
                if (++emptyWaits >= 4 && callback)
                {
                    emptyWaits = 0;
                    const int silFrames = static_cast<int>(sr * 0.02);
                    monoBuf.assign(static_cast<size_t>(silFrames), 0.0f);
                    callback(monoBuf.data(), silFrames, -60.0f, -60.0f, sr);
                }
                continue;
            }
            emptyWaits = 0;

            while (packetLength > 0 && !threadShouldExit())
            {
                BYTE* pData = nullptr;
                UINT32 numFrames = 0;
                DWORD flags = 0;

                if (FAILED(captureClient->GetBuffer(&pData, &numFrames, &flags, nullptr, nullptr)))
                    break;

                if (numFrames > 0 && callback)
                {
                    if ((flags & AUDCLNT_BUFFERFLAGS_SILENT) != 0 || pData == nullptr)
                    {
                        monoBuf.assign(numFrames, 0.0f);
                        callback(monoBuf.data(), static_cast<int>(numFrames), -60.0f, -60.0f, sr);
                    }
                    else
                    {
                        monoBuf.resize(numFrames);
                        double sumL = 0.0, sumR = 0.0;

                        if (isFloat && pwfx->wBitsPerSample == 32)
                        {
                            const float* f = reinterpret_cast<const float*>(pData);
                            for (UINT32 i = 0; i < numFrames; ++i)
                            {
                                const float sL = f[i * static_cast<UINT32>(numCh)];
                                const float sR = (numCh > 1) ? f[i * static_cast<UINT32>(numCh) + 1] : sL;
                                sumL += static_cast<double>(sL) * static_cast<double>(sL);
                                sumR += static_cast<double>(sR) * static_cast<double>(sR);
                                monoBuf[i] = 0.5f * (sL + sR);
                            }
                        }
                        else if (!isFloat && pwfx->wBitsPerSample == 16)
                        {
                            const int16_t* s16 = reinterpret_cast<const int16_t*>(pData);
                            constexpr float inv32768 = 1.0f / 32768.0f;
                            for (UINT32 i = 0; i < numFrames; ++i)
                            {
                                const float sL = static_cast<float>(s16[i * static_cast<UINT32>(numCh)]) * inv32768;
                                const float sR = (numCh > 1) ? (static_cast<float>(s16[i * static_cast<UINT32>(numCh) + 1]) * inv32768) : sL;
                                sumL += static_cast<double>(sL) * static_cast<double>(sL);
                                sumR += static_cast<double>(sR) * static_cast<double>(sR);
                                monoBuf[i] = 0.5f * (sL + sR);
                            }
                        }
                        else if (!isFloat && pwfx->wBitsPerSample == 24)
                        {
                            constexpr float inv8388608 = 1.0f / 8388608.0f;
                            for (UINT32 i = 0; i < numFrames; ++i)
                            {
                                const size_t base = static_cast<size_t>(i) * static_cast<size_t>(numCh) * 3u;
                                auto read24 = [&](size_t off) -> float
                                {
                                    int32_t v = static_cast<int32_t>(pData[off])
                                              | (static_cast<int32_t>(pData[off + 1]) << 8)
                                              | (static_cast<int32_t>(static_cast<int8_t>(pData[off + 2])) << 16);
                                    return static_cast<float>(v) * inv8388608;
                                };
                                const float sL = read24(base);
                                const float sR = (numCh > 1) ? read24(base + 3u) : sL;
                                sumL += static_cast<double>(sL) * static_cast<double>(sL);
                                sumR += static_cast<double>(sR) * static_cast<double>(sR);
                                monoBuf[i] = 0.5f * (sL + sR);
                            }
                        }
                        else if (!isFloat && pwfx->wBitsPerSample == 32)
                        {
                            const int32_t* s32 = reinterpret_cast<const int32_t*>(pData);
                            constexpr float invMax = 1.0f / 2147483648.0f;
                            for (UINT32 i = 0; i < numFrames; ++i)
                            {
                                const float sL = static_cast<float>(s32[i * static_cast<UINT32>(numCh)]) * invMax;
                                const float sR = (numCh > 1) ? (static_cast<float>(s32[i * static_cast<UINT32>(numCh) + 1]) * invMax) : sL;
                                sumL += static_cast<double>(sL) * static_cast<double>(sL);
                                sumR += static_cast<double>(sR) * static_cast<double>(sR);
                                monoBuf[i] = 0.5f * (sL + sR);
                            }
                        }
                        else
                        {
                            std::fill(monoBuf.begin(), monoBuf.end(), 0.0f);
                        }

                        const float rmsL = static_cast<float>(std::sqrt(sumL / static_cast<double>(numFrames)));
                        const float rmsR = static_cast<float>(std::sqrt(sumR / static_cast<double>(numFrames)));
                        const float dbL = juce::Decibels::gainToDecibels(rmsL, -60.0f);
                        const float dbR = juce::Decibels::gainToDecibels(rmsR, -60.0f);
                        callback(monoBuf.data(), static_cast<int>(numFrames), dbL, dbR, sr);
                    }
                }

                captureClient->ReleaseBuffer(numFrames);
                if (FAILED(captureClient->GetNextPacketSize(&packetLength)))
                    break;
            }
        }

        cleanup();
#endif
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WasapiLoopbackCapture)
};

} // namespace detector
