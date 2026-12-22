#pragma once

#include <string>
#include <vector>

namespace resolvex {

struct AudioDeviceInfo {
    std::string id;
    std::string name;
    std::string direction;
};

class AudioDeviceService final {
public:
    [[nodiscard]] static const char* backendName();
    [[nodiscard]] std::vector<AudioDeviceInfo> listActiveDevices() const;
};

} // namespace resolvex
