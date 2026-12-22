#pragma once

#include <string>
#include <vector>

namespace resolvex {

struct AudioDeviceInfo {
    std::string id;
    std::string name;
    std::string direction;
};

struct AudioProbeResult {
    bool available { false };
    std::string backend;
    std::string deviceName;
    unsigned int sampleRate { 0 };
    unsigned int channels { 0 };
    unsigned int bufferFrames { 0 };
    double estimatedLatencyMs { 0.0 };
};

class AudioDeviceService final {
public:
    [[nodiscard]] static const char* backendName();
    [[nodiscard]] std::vector<AudioDeviceInfo> listActiveDevices() const;
    [[nodiscard]] AudioProbeResult probeDefaultOutput() const;
};

} // namespace resolvex
