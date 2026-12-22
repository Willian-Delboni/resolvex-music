#include "resolvex/audio_devices.hpp"

#if defined(_WIN32)
#include <windows.h>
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
} // namespace resolvex

#else
namespace resolvex {
const char* AudioDeviceService::backendName() { return "unsupported"; }
std::vector<AudioDeviceInfo> AudioDeviceService::listActiveDevices() const { return {}; }
} // namespace resolvex
#endif
