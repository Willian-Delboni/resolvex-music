#include "resolvex/audio_engine.hpp"

#include <algorithm>
#include <cmath>

namespace resolvex {

StereoBuffer AudioEngine::process(const std::span<const TrackInput> tracks, const std::size_t frames) const {
    StereoBuffer output { std::vector<float>(frames, 0.0F), std::vector<float>(frames, 0.0F) };
    const bool anySolo = std::ranges::any_of(tracks, [](const TrackInput& track) { return track.state.solo; });
    constexpr float halfPi = 1.57079632679F;

    for (const auto& track : tracks) {
        if (track.state.mute || (anySolo && !track.state.solo)) continue;
        const float pan = std::clamp(track.state.pan, -1.0F, 1.0F);
        const float angle = (pan + 1.0F) * 0.5F * halfPi;
        const float leftGain = std::cos(angle) * std::max(0.0F, track.state.gain);
        const float rightGain = std::sin(angle) * std::max(0.0F, track.state.gain);
        const auto available = std::min(frames, track.mono.size());
        for (std::size_t frame = 0; frame < available; ++frame) {
            output.left[frame] += track.mono[frame] * leftGain;
            output.right[frame] += track.mono[frame] * rightGain;
        }
    }
    return output;
}

} // namespace resolvex
