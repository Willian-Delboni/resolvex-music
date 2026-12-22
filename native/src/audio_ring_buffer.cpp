#include "resolvex/audio_ring_buffer.hpp"

#include <algorithm>
#include <stdexcept>

namespace resolvex {

AudioRingBuffer::AudioRingBuffer(const std::size_t capacityFrames, const std::size_t channels)
    : capacityFrames_ { capacityFrames }, channels_ { channels }, samples_(capacityFrames * channels, 0.0F) {
    if (capacityFrames == 0 || channels == 0) throw std::invalid_argument("buffer de áudio exige quadros e canais");
}

std::size_t AudioRingBuffer::availableToRead() const noexcept {
    const auto write = writeFrame_.load(std::memory_order_acquire);
    const auto read = readFrame_.load(std::memory_order_acquire);
    return write - read;
}

std::size_t AudioRingBuffer::availableToWrite() const noexcept {
    return capacityFrames_ - availableToRead();
}

std::size_t AudioRingBuffer::write(const std::span<const float> interleaved) noexcept {
    const auto requestedFrames = interleaved.size() / channels_;
    const auto read = readFrame_.load(std::memory_order_acquire);
    const auto write = writeFrame_.load(std::memory_order_relaxed);
    const auto frames = std::min(requestedFrames, capacityFrames_ - (write - read));
    for (std::size_t frame = 0; frame < frames; ++frame) {
        const auto destination = ((write + frame) % capacityFrames_) * channels_;
        const auto source = frame * channels_;
        std::copy_n(interleaved.data() + source, channels_, samples_.data() + destination);
    }
    writeFrame_.store(write + frames, std::memory_order_release);
    return frames;
}

std::size_t AudioRingBuffer::read(const std::span<float> interleaved) noexcept {
    const auto requestedFrames = interleaved.size() / channels_;
    const auto read = readFrame_.load(std::memory_order_relaxed);
    const auto write = writeFrame_.load(std::memory_order_acquire);
    const auto frames = std::min(requestedFrames, write - read);
    for (std::size_t frame = 0; frame < frames; ++frame) {
        const auto source = ((read + frame) % capacityFrames_) * channels_;
        const auto destination = frame * channels_;
        std::copy_n(samples_.data() + source, channels_, interleaved.data() + destination);
    }
    readFrame_.store(read + frames, std::memory_order_release);
    return frames;
}

void AudioRingBuffer::clear() noexcept {
    const auto write = writeFrame_.load(std::memory_order_acquire);
    readFrame_.store(write, std::memory_order_release);
}

} // namespace resolvex
