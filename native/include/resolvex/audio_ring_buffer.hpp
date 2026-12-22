#pragma once

#include <atomic>
#include <cstddef>
#include <span>
#include <vector>

namespace resolvex {

// Buffer SPSC (um produtor, um consumidor) para transportar áudio intercalado
// sem bloqueios e sem alocações dentro do callback de tempo real.
class AudioRingBuffer final {
public:
    AudioRingBuffer(std::size_t capacityFrames, std::size_t channels);

    [[nodiscard]] std::size_t channels() const noexcept { return channels_; }
    [[nodiscard]] std::size_t capacityFrames() const noexcept { return capacityFrames_; }
    [[nodiscard]] std::size_t availableToRead() const noexcept;
    [[nodiscard]] std::size_t availableToWrite() const noexcept;

    std::size_t write(std::span<const float> interleaved) noexcept;
    std::size_t read(std::span<float> interleaved) noexcept;
    void clear() noexcept;

private:
    std::size_t capacityFrames_;
    std::size_t channels_;
    std::vector<float> samples_;
    alignas(64) std::atomic<std::size_t> readFrame_ { 0 };
    alignas(64) std::atomic<std::size_t> writeFrame_ { 0 };
};

} // namespace resolvex
