#include "resolvex/audio_output.hpp"

#include "resolvex/audio_devices.hpp"

#include <algorithm>
#include <thread>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#include <audioclient.h>
#include <mmdeviceapi.h>

namespace {
constexpr GUID floatSubformat { WAVE_FORMAT_IEEE_FLOAT, 0x0000, 0x0010, { 0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71 } };

bool isFloatFormat(const WAVEFORMATEX* format) {
    if (format == nullptr) return false;
    if (format->wFormatTag == WAVE_FORMAT_IEEE_FLOAT) return true;
    if (format->wFormatTag != WAVE_FORMAT_EXTENSIBLE || format->cbSize < 22) return false;
    const auto* extensible = reinterpret_cast<const WAVEFORMATEXTENSIBLE*>(format);
    return IsEqualGUID(extensible->SubFormat, floatSubformat);
}
} // namespace

namespace resolvex {
AudioStreamProbeResult AudioOutputService::runSilentProbe(const std::chrono::milliseconds duration) const {
    AudioStreamProbeResult result;
    result.backend = AudioDeviceService::backendName();
    const HRESULT initialized = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    IMMDeviceEnumerator* enumerator = nullptr;
    IMMDevice* device = nullptr;
    IAudioClient* client = nullptr;
    IAudioRenderClient* renderer = nullptr;
    WAVEFORMATEX* format = nullptr;
    HANDLE event = nullptr;
    auto finish = [&] {
        if (event != nullptr) CloseHandle(event);
        if (format != nullptr) CoTaskMemFree(format);
        if (renderer != nullptr) renderer->Release();
        if (client != nullptr) client->Release();
        if (device != nullptr) device->Release();
        if (enumerator != nullptr) enumerator->Release();
        if (SUCCEEDED(initialized)) CoUninitialize();
    };
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&enumerator))) || enumerator == nullptr ||
        FAILED(enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &device)) || device == nullptr ||
        FAILED(device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&client))) || client == nullptr ||
        FAILED(client->GetMixFormat(&format)) || format == nullptr) {
        result.error = "dispositivo de saída indisponível";
        finish();
        return result;
    }
    result.available = true;
    result.sampleRate = format->nSamplesPerSec;
    result.channels = format->nChannels;
    if (!isFloatFormat(format)) {
        result.error = "formato compartilhado não é float32";
        finish();
        return result;
    }
    event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (event == nullptr || FAILED(client->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_EVENTCALLBACK, 0, 0, format, nullptr)) ||
        FAILED(client->SetEventHandle(event)) || FAILED(client->GetBufferSize(reinterpret_cast<UINT32*>(&result.bufferFrames))) ||
        FAILED(client->GetService(IID_PPV_ARGS(&renderer))) || renderer == nullptr) {
        result.error = "não foi possível inicializar o callback WASAPI";
        finish();
        return result;
    }
    RealtimeAudioPump pump { static_cast<std::size_t>(result.bufferFrames) * 4, result.channels };
    std::vector<float> silence(static_cast<std::size_t>(result.bufferFrames) * result.channels, 0.0F);
    BYTE* initial = nullptr;
    if (FAILED(renderer->GetBuffer(result.bufferFrames, &initial))) {
        result.error = "não foi possível preparar o buffer WASAPI";
        finish();
        return result;
    }
    std::fill_n(reinterpret_cast<float*>(initial), silence.size(), 0.0F);
    renderer->ReleaseBuffer(result.bufferFrames, 0);
    if (FAILED(client->Start())) {
        result.error = "não foi possível iniciar o dispositivo WASAPI";
        finish();
        return result;
    }
    result.started = true;
    const auto deadline = std::chrono::steady_clock::now() + duration;
    while (std::chrono::steady_clock::now() < deadline) {
        if (WaitForSingleObject(event, 250) != WAIT_OBJECT_0) continue;
        UINT32 padding = 0;
        if (FAILED(client->GetCurrentPadding(&padding))) continue;
        const UINT32 frames = result.bufferFrames - padding;
        if (frames == 0) continue;
        BYTE* data = nullptr;
        if (FAILED(renderer->GetBuffer(frames, &data))) continue;
        const auto sampleCount = static_cast<std::size_t>(frames) * result.channels;
        pump.push(std::span<const float> { silence.data(), sampleCount });
        pump.render(std::span<float> { reinterpret_cast<float*>(data), sampleCount });
        renderer->ReleaseBuffer(frames, 0);
    }
    client->Stop();
    result.stats = pump.stats();
    finish();
    return result;
}
} // namespace resolvex

#elif defined(__APPLE__)
#include <CoreAudio/CoreAudio.h>

namespace {
struct ProbeState {
    resolvex::RealtimeAudioPump pump;
    std::vector<float> scratch;
    std::vector<float> silence;
    std::size_t channels;
    std::size_t maximumFrames;
};

OSStatus renderSilence(AudioDeviceID, const AudioTimeStamp*, const AudioBufferList*, const AudioTimeStamp*, AudioBufferList* output, const AudioTimeStamp*, void* context) {
    auto& state = *static_cast<ProbeState*>(context);
    if (output == nullptr || output->mNumberBuffers == 0) return noErr;
    const auto firstChannels = std::max<UInt32>(1, output->mBuffers[0].mNumberChannels);
    const auto requested = static_cast<std::size_t>(output->mBuffers[0].mDataByteSize) / (sizeof(float) * firstChannels);
    const auto frames = std::min(requested, state.maximumFrames);
    const auto samples = frames * state.channels;
    state.pump.push(std::span<const float> { state.silence.data(), samples });
    state.pump.render(std::span<float> { state.scratch.data(), samples });
    std::size_t channelOffset = 0;
    for (UInt32 bufferIndex = 0; bufferIndex < output->mNumberBuffers; ++bufferIndex) {
        auto& buffer = output->mBuffers[bufferIndex];
        auto* destination = static_cast<float*>(buffer.mData);
        if (destination == nullptr) continue;
        for (std::size_t frame = 0; frame < frames; ++frame) {
            for (UInt32 channel = 0; channel < buffer.mNumberChannels; ++channel) {
                destination[frame * buffer.mNumberChannels + channel] = state.scratch[frame * state.channels + channelOffset + channel];
            }
        }
        channelOffset += buffer.mNumberChannels;
    }
    return noErr;
}
} // namespace

namespace resolvex {
AudioStreamProbeResult AudioOutputService::runSilentProbe(const std::chrono::milliseconds duration) const {
    AudioStreamProbeResult result;
    result.backend = AudioDeviceService::backendName();
    AudioDeviceID device = kAudioObjectUnknown;
    UInt32 size = sizeof(device);
    AudioObjectPropertyAddress defaultAddress { kAudioHardwarePropertyDefaultOutputDevice, kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain };
    if (AudioObjectGetPropertyData(kAudioObjectSystemObject, &defaultAddress, 0, nullptr, &size, &device) != noErr || device == kAudioObjectUnknown) {
        result.error = "dispositivo de saída indisponível";
        return result;
    }
    result.available = true;
    Float64 rate = 0;
    UInt32 frames = 0;
    AudioObjectPropertyAddress rateAddress { kAudioDevicePropertyNominalSampleRate, kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain };
    size = sizeof(rate);
    AudioObjectGetPropertyData(device, &rateAddress, 0, nullptr, &size, &rate);
    AudioObjectPropertyAddress frameAddress { kAudioDevicePropertyBufferFrameSize, kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain };
    size = sizeof(frames);
    AudioObjectGetPropertyData(device, &frameAddress, 0, nullptr, &size, &frames);
    const auto deviceProbe = AudioDeviceService {}.probeDefaultOutput();
    result.sampleRate = static_cast<unsigned int>(rate);
    result.channels = deviceProbe.channels;
    result.bufferFrames = frames;
    if (result.sampleRate == 0 || result.channels == 0 || result.bufferFrames == 0) {
        result.error = "formato Core Audio inválido";
        return result;
    }
    ProbeState state {
        RealtimeAudioPump { static_cast<std::size_t>(frames) * 4, result.channels },
        std::vector<float>(static_cast<std::size_t>(frames) * result.channels, 0.0F),
        std::vector<float>(static_cast<std::size_t>(frames) * result.channels, 0.0F),
        result.channels,
        frames
    };
    AudioDeviceIOProcID callback = nullptr;
    if (AudioDeviceCreateIOProcID(device, renderSilence, &state, &callback) != noErr || callback == nullptr || AudioDeviceStart(device, callback) != noErr) {
        if (callback != nullptr) AudioDeviceDestroyIOProcID(device, callback);
        result.error = "não foi possível iniciar o callback Core Audio";
        return result;
    }
    result.started = true;
    std::this_thread::sleep_for(duration);
    AudioDeviceStop(device, callback);
    AudioDeviceDestroyIOProcID(device, callback);
    result.stats = state.pump.stats();
    return result;
}
} // namespace resolvex

#else
namespace resolvex {
AudioStreamProbeResult AudioOutputService::runSilentProbe(std::chrono::milliseconds) const {
    return { false, false, AudioDeviceService::backendName(), "backend sem suporte" };
}
} // namespace resolvex
#endif
