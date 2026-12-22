#include "resolvex/realtime_audio_pump.hpp"

#include <algorithm>

namespace resolvex {

RealtimeAudioPump::RealtimeAudioPump(const std::size_t capacityFrames, const std::size_t channels)
    : buffer_ { capacityFrames, channels } {}

std::size_t RealtimeAudioPump::push(const std::span<const float> interleaved) noexcept {
    const auto requested = interleaved.size() / channels();
    const auto written = buffer_.write(interleaved);
    if (written < requested) {
        overrunCount_.fetch_add(1, std::memory_order_relaxed);
        droppedFrames_.fetch_add(requested - written, std::memory_order_relaxed);
    }
    return written;
}

std::size_t RealtimeAudioPump::render(const std::span<float> interleavedOutput) noexcept {
    const auto requested = interleavedOutput.size() / channels();
    const auto samples = requested * channels();
    const auto read = buffer_.read(interleavedOutput.first(samples));
    if (read < requested) {
        const auto firstMissingSample = read * channels();
        std::fill(interleavedOutput.begin() + static_cast<std::ptrdiff_t>(firstMissingSample), interleavedOutput.begin() + static_cast<std::ptrdiff_t>(samples), 0.0F);
        underrunCount_.fetch_add(1, std::memory_order_relaxed);
        underrunFrames_.fetch_add(requested - read, std::memory_order_relaxed);
    }
    callbackCount_.fetch_add(1, std::memory_order_relaxed);
    renderedFrames_.fetch_add(requested, std::memory_order_relaxed);
    return read;
}

RealtimeAudioStats RealtimeAudioPump::stats() const noexcept {
    return {
        callbackCount_.load(std::memory_order_relaxed),
        renderedFrames_.load(std::memory_order_relaxed),
        underrunCount_.load(std::memory_order_relaxed),
        underrunFrames_.load(std::memory_order_relaxed),
        overrunCount_.load(std::memory_order_relaxed),
        droppedFrames_.load(std::memory_order_relaxed)
    };
}

void RealtimeAudioPump::reset() noexcept {
    buffer_.clear();
    callbackCount_.store(0, std::memory_order_relaxed);
    renderedFrames_.store(0, std::memory_order_relaxed);
    underrunCount_.store(0, std::memory_order_relaxed);
    underrunFrames_.store(0, std::memory_order_relaxed);
    overrunCount_.store(0, std::memory_order_relaxed);
    droppedFrames_.store(0, std::memory_order_relaxed);
}

} // namespace resolvex
