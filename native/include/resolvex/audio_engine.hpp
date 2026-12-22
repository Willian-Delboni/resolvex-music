#pragma once

#include <cstddef>
#include <span>
#include <vector>

namespace resolvex {

struct TrackState {
    float gain { 1.0F };
    float pan { 0.0F };
    bool mute { false };
    bool solo { false };
};

struct TrackInput {
    TrackState state;
    std::span<const float> mono;
};

struct StereoBuffer {
    std::vector<float> left;
    std::vector<float> right;
};

class AudioEngine final {
public:
    [[nodiscard]] StereoBuffer process(std::span<const TrackInput> tracks, std::size_t frames) const;
};

} // namespace resolvex
