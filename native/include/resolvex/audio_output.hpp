#pragma once

#include "resolvex/realtime_audio_pump.hpp"

#include <chrono>
#include <string>

namespace resolvex {

struct AudioStreamProbeResult {
    bool available { false };
    bool started { false };
    std::string backend;
    std::string error;
    unsigned int sampleRate { 0 };
    unsigned int channels { 0 };
    unsigned int bufferFrames { 0 };
    RealtimeAudioStats stats;
};

class AudioOutputService final {
public:
    // Abre o dispositivo padrão em modo compartilhado e processa somente
    // silêncio. Serve para validar o callback físico sem emitir som.
    [[nodiscard]] AudioStreamProbeResult runSilentProbe(std::chrono::milliseconds duration) const;
};

} // namespace resolvex
