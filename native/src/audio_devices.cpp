#include "resolvex/audio_devices.hpp"

#if defined(_WIN32)
#include <windows.h>
#include <audioclient.h>
#include <functiondiscoverykeys_devpkey.h>
#include <mmdeviceapi.h>
#include <propvarutil.h>

namespace {
std::string utf8(const wchar_t* value) {
    if (value == nullptr) return {};
    const int size = WideCharToMultiByte(CP_UTF8, 0, value, -1, nullptr, 0, nullptr, nullptr);
    if (size <= 1) return {};
    std::string result(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, value, -1, result.data(), size, nullptr, nullptr);
    result.pop_back();
    return result;
}

void appendDevices(IMMDeviceEnumerator* enumerator, const EDataFlow flow, const char* direction, std::vector<resolvex::AudioDeviceInfo>& output) {
    IMMDeviceCollection* collection = nullptr;
    if (FAILED(enumerator->EnumAudioEndpoints(flow, DEVICE_STATE_ACTIVE, &collection)) || collection == nullptr) return;
    UINT count = 0;
    collection->GetCount(&count);
    for (UINT index = 0; index < count; ++index) {
        IMMDevice* device = nullptr;
        if (FAILED(collection->Item(index, &device)) || device == nullptr) continue;
        LPWSTR deviceId = nullptr;
        IPropertyStore* properties = nullptr;
        PROPVARIANT name;
        PropVariantInit(&name);
        if (SUCCEEDED(device->GetId(&deviceId)) && SUCCEEDED(device->OpenPropertyStore(STGM_READ, &properties)) && properties != nullptr && SUCCEEDED(properties->GetValue(PKEY_Device_FriendlyName, &name))) {
            output.push_back({ utf8(deviceId), name.vt == VT_LPWSTR ? utf8(name.pwszVal) : "Dispositivo de áudio", direction });
        }
        PropVariantClear(&name);
        if (properties != nullptr) properties->Release();
        if (deviceId != nullptr) CoTaskMemFree(deviceId);
        device->Release();
    }
    collection->Release();
}
} // namespace

namespace resolvex {
const char* AudioDeviceService::backendName() { return "WASAPI"; }
std::vector<AudioDeviceInfo> AudioDeviceService::listActiveDevices() const {
    std::vector<AudioDeviceInfo> devices;
    const HRESULT initialized = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    IMMDeviceEnumerator* enumerator = nullptr;
    if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&enumerator))) && enumerator != nullptr) {
        appendDevices(enumerator, eCapture, "input", devices);
        appendDevices(enumerator, eRender, "output", devices);
        enumerator->Release();
    }
    if (SUCCEEDED(initialized)) CoUninitialize();
    return devices;
}

AudioProbeResult AudioDeviceService::probeDefaultOutput() const {
    AudioProbeResult result;
    result.backend = backendName();
    const HRESULT initialized = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    IMMDeviceEnumerator* enumerator = nullptr;
    IMMDevice* device = nullptr;
    IAudioClient* client = nullptr;
    IPropertyStore* properties = nullptr;
    WAVEFORMATEX* format = nullptr;
    PROPVARIANT name;
    PropVariantInit(&name);
    if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&enumerator))) && enumerator != nullptr &&
        SUCCEEDED(enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &device)) && device != nullptr &&
        SUCCEEDED(device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&client))) && client != nullptr &&
        SUCCEEDED(client->GetMixFormat(&format)) && format != nullptr) {
        result.sampleRate = format->nSamplesPerSec;
        result.channels = format->nChannels;
        if (SUCCEEDED(client->Initialize(AUDCLNT_SHAREMODE_SHARED, 0, 0, 0, format, nullptr))) {
            UINT32 frames = 0;
            if (SUCCEEDED(client->GetBufferSize(&frames))) {
                result.bufferFrames = frames;
                result.estimatedLatencyMs = result.sampleRate == 0 ? 0.0 : 1000.0 * static_cast<double>(frames) / result.sampleRate;
                result.available = true;
            }
        }
        if (SUCCEEDED(device->OpenPropertyStore(STGM_READ, &properties)) && properties != nullptr && SUCCEEDED(properties->GetValue(PKEY_Device_FriendlyName, &name)) && name.vt == VT_LPWSTR) result.deviceName = utf8(name.pwszVal);
    }
    PropVariantClear(&name);
    if (format != nullptr) CoTaskMemFree(format);
    if (properties != nullptr) properties->Release();
    if (client != nullptr) client->Release();
    if (device != nullptr) device->Release();
    if (enumerator != nullptr) enumerator->Release();
    if (SUCCEEDED(initialized)) CoUninitialize();
    return result;
}
} // namespace resolvex

#elif defined(__APPLE__)
#include <CoreAudio/CoreAudio.h>
#include <CoreFoundation/CoreFoundation.h>

namespace {
std::string fromCfString(CFStringRef value) {
    if (value == nullptr) return {};
    char buffer[1024] {};
    return CFStringGetCString(value, buffer, sizeof(buffer), kCFStringEncodingUTF8) ? buffer : "";
}

std::string stringProperty(AudioDeviceID device, AudioObjectPropertySelector selector) {
    AudioObjectPropertyAddress address { selector, kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain };
    CFStringRef value = nullptr;
    UInt32 size = sizeof(value);
    if (AudioObjectGetPropertyData(device, &address, 0, nullptr, &size, &value) != noErr) return {};
    const auto result = fromCfString(value);
    if (value != nullptr) CFRelease(value);
    return result;
}

bool hasStreams(AudioDeviceID device, AudioObjectPropertyScope scope) {
    AudioObjectPropertyAddress address { kAudioDevicePropertyStreams, scope, kAudioObjectPropertyElementMain };
    UInt32 size = 0;
    return AudioObjectGetPropertyDataSize(device, &address, 0, nullptr, &size) == noErr && size > 0;
}
} // namespace

namespace resolvex {
const char* AudioDeviceService::backendName() { return "Core Audio"; }
std::vector<AudioDeviceInfo> AudioDeviceService::listActiveDevices() const {
    AudioObjectPropertyAddress address { kAudioHardwarePropertyDevices, kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain };
    UInt32 size = 0;
    if (AudioObjectGetPropertyDataSize(kAudioObjectSystemObject, &address, 0, nullptr, &size) != noErr) return {};
    std::vector<AudioDeviceID> ids(size / sizeof(AudioDeviceID));
    if (AudioObjectGetPropertyData(kAudioObjectSystemObject, &address, 0, nullptr, &size, ids.data()) != noErr) return {};
    std::vector<AudioDeviceInfo> devices;
    for (const auto id : ids) {
        const bool input = hasStreams(id, kAudioDevicePropertyScopeInput), output = hasStreams(id, kAudioDevicePropertyScopeOutput);
        devices.push_back({ stringProperty(id, kAudioDevicePropertyDeviceUID), stringProperty(id, kAudioObjectPropertyName), input && output ? "input-output" : input ? "input" : "output" });
    }
    return devices;
}

AudioProbeResult AudioDeviceService::probeDefaultOutput() const {
    AudioProbeResult result;
    result.backend = backendName();
    AudioDeviceID device = kAudioObjectUnknown;
    UInt32 size = sizeof(device);
    AudioObjectPropertyAddress defaultAddress { kAudioHardwarePropertyDefaultOutputDevice, kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain };
    if (AudioObjectGetPropertyData(kAudioObjectSystemObject, &defaultAddress, 0, nullptr, &size, &device) != noErr || device == kAudioObjectUnknown) return result;
    result.deviceName = stringProperty(device, kAudioObjectPropertyName);
    Float64 rate = 0;
    UInt32 frames = 0;
    UInt32 latency = 0;
    UInt32 safety = 0;
    AudioObjectPropertyAddress rateAddress { kAudioDevicePropertyNominalSampleRate, kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain };
    size = sizeof(rate);
    AudioObjectGetPropertyData(device, &rateAddress, 0, nullptr, &size, &rate);
    AudioObjectPropertyAddress bufferAddress { kAudioDevicePropertyBufferFrameSize, kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain };
    size = sizeof(frames);
    AudioObjectGetPropertyData(device, &bufferAddress, 0, nullptr, &size, &frames);
    AudioObjectPropertyAddress latencyAddress { kAudioDevicePropertyLatency, kAudioDevicePropertyScopeOutput, kAudioObjectPropertyElementMain };
    size = sizeof(latency);
    AudioObjectGetPropertyData(device, &latencyAddress, 0, nullptr, &size, &latency);
    AudioObjectPropertyAddress safetyAddress { kAudioDevicePropertySafetyOffset, kAudioDevicePropertyScopeOutput, kAudioObjectPropertyElementMain };
    size = sizeof(safety);
    AudioObjectGetPropertyData(device, &safetyAddress, 0, nullptr, &size, &safety);
    AudioObjectPropertyAddress streamsAddress { kAudioDevicePropertyStreamConfiguration, kAudioDevicePropertyScopeOutput, kAudioObjectPropertyElementMain };
    UInt32 streamsSize = 0;
    if (AudioObjectGetPropertyDataSize(device, &streamsAddress, 0, nullptr, &streamsSize) == noErr && streamsSize > 0) {
        std::vector<unsigned char> storage(streamsSize);
        auto* list = reinterpret_cast<AudioBufferList*>(storage.data());
        if (AudioObjectGetPropertyData(device, &streamsAddress, 0, nullptr, &streamsSize, list) == noErr) {
            for (UInt32 index = 0; index < list->mNumberBuffers; ++index) result.channels += list->mBuffers[index].mNumberChannels;
        }
    }
    result.sampleRate = static_cast<unsigned int>(rate);
    result.bufferFrames = frames;
    result.estimatedLatencyMs = rate <= 0.0 ? 0.0 : 1000.0 * static_cast<double>(frames + latency + safety) / rate;
    result.available = result.sampleRate > 0 && result.channels > 0 && result.bufferFrames > 0;
    return result;
}
} // namespace resolvex

#else
namespace resolvex {
const char* AudioDeviceService::backendName() { return "unsupported"; }
std::vector<AudioDeviceInfo> AudioDeviceService::listActiveDevices() const { return {}; }
AudioProbeResult AudioDeviceService::probeDefaultOutput() const { return { false, backendName(), {}, 0, 0, 0, 0.0 }; }
} // namespace resolvex
#endif
