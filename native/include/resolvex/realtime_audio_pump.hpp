#pragma once

#include "resolvex/audio_ring_buffer.hpp"

#include <atomic>
#include <cstddef>
#include <span>

namespace resolvex {

struct RealtimeAudioStats {
    std::size_t callbackCount { 0 };
    std::size_t renderedFrames { 0 };
    std::size_t underrunCount { 0 };
    std::size_t underrunFrames { 0 };
    std::size_t overrunCount { 0 };
    std::size_t droppedFrames { 0 };
};

// Faz a ponte entre a thread de processamento e o callback do dispositivo.
// push() é chamado pelo produtor; render() é chamado pela thread de áudio.
class RealtimeAudioPump final {
public:
    RealtimeAudioPump(std::size_t capacityFrames, std::size_t channels);

    [[nodiscard]] std::size_t channels() const noexcept { return buffer_.channels(); }
    std::size_t push(std::span<const float> interleaved) noexcept;
    std::size_t render(std::span<float> interleavedOutput) noexcept;
    [[nodiscard]] RealtimeAudioStats stats() const noexcept;
    void reset() noexcept;

private:
    AudioRingBuffer buffer_;
    std::atomic<std::size_t> callbackCount_ { 0 };
    std::atomic<std::size_t> renderedFrames_ { 0 };
    std::atomic<std::size_t> underrunCount_ { 0 };
    std::atomic<std::size_t> underrunFrames_ { 0 };
    std::atomic<std::size_t> overrunCount_ { 0 };
    std::atomic<std::size_t> droppedFrames_ { 0 };
};

} // namespace resolvex
