#include "resolvex/audio_engine.hpp"
#include "resolvex/audio_devices.hpp"
#include "resolvex/audio_output.hpp"

#include <chrono>
#include <iostream>
#include <string_view>

namespace {
std::string jsonEscape(const std::string& value) {
    std::string output;
    for (const char character : value) {
        if (character == '\\' || character == '"') output.push_back('\\');
        output.push_back(character);
    }
    return output;
}
}

int main(const int argc, const char* const* argv) {
    const resolvex::AudioEngine engine;
    const std::string_view command = argc == 1 ? "--health" : argv[1];
    if (command == "--devices") {
        const resolvex::AudioDeviceService service;
        const auto devices = service.listActiveDevices();
        std::cout << "{\"backend\":\"" << service.backendName() << "\",\"devices\":[";
        for (std::size_t index = 0; index < devices.size(); ++index) {
            if (index != 0) std::cout << ',';
            const auto& device = devices[index];
            std::cout << "{\"id\":\"" << jsonEscape(device.id) << "\",\"name\":\"" << jsonEscape(device.name) << "\",\"direction\":\"" << device.direction << "\"}";
        }
        std::cout << "]}\n";
        return 0;
    }
    if (command == "--audio-probe") {
        const resolvex::AudioDeviceService service;
        const auto probe = service.probeDefaultOutput();
        std::cout << "{\"available\":" << (probe.available ? "true" : "false") << ",\"backend\":\"" << jsonEscape(probe.backend) << "\",\"deviceName\":\"" << jsonEscape(probe.deviceName) << "\",\"sampleRate\":" << probe.sampleRate << ",\"channels\":" << probe.channels << ",\"bufferFrames\":" << probe.bufferFrames << ",\"estimatedLatencyMs\":" << probe.estimatedLatencyMs << "}\n";
        return 0;
    }
    if (command == "--stream-probe") {
        const auto probe = resolvex::AudioOutputService {}.runSilentProbe(std::chrono::milliseconds { 250 });
        std::cout << "{\"available\":" << (probe.available ? "true" : "false") << ",\"started\":" << (probe.started ? "true" : "false") << ",\"backend\":\"" << jsonEscape(probe.backend) << "\",\"error\":\"" << jsonEscape(probe.error) << "\",\"sampleRate\":" << probe.sampleRate << ",\"channels\":" << probe.channels << ",\"bufferFrames\":" << probe.bufferFrames << ",\"callbacks\":" << probe.stats.callbackCount << ",\"renderedFrames\":" << probe.stats.renderedFrames << ",\"underruns\":" << probe.stats.underrunCount << ",\"overruns\":" << probe.stats.overrunCount << "}\n";
        return probe.available && !probe.started ? 3 : 0;
    }
    if (command != "--health") {
        std::cerr << "comando desconhecido\n";
        return 2;
    }
    std::cout << R"({"engine":"Resolvex Audio Engine","version":"0.1.0","status":"ready","audio":"offline-mixer","protocol":1})" << '\n';
    return 0;
}
