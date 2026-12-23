#pragma once

#include "core/PerformanceEventModel.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <type_traits>

namespace hms::core {

// Single-producer/single-consumer queue for the VST3 audio thread -> capture
// worker handoff. Exactly one producer and one consumer are supported.
// push/pop are bounded, allocation-free, and never wait for the other thread.
class PerformanceEventQueue {
public:
    static constexpr std::uint32_t kCapacity = 4096;

    PerformanceEventQueue() = default;
    PerformanceEventQueue(const PerformanceEventQueue&) = delete;
    PerformanceEventQueue& operator=(const PerformanceEventQueue&) = delete;

    [[nodiscard]] bool tryPush(const PerformanceEvent& event) noexcept {
        if (!event.isValid()) return false;
        const auto write = writeIndex_.load(std::memory_order_relaxed);
        const auto read = readIndex_.load(std::memory_order_acquire);
        if (write - read >= kCapacity) {
            droppedEvents_.fetch_add(1, std::memory_order_relaxed);
            return false;
        }
        events_[write & (kCapacity - 1)] = event;
        writeIndex_.store(write + 1, std::memory_order_release);
        return true;
    }

    [[nodiscard]] bool tryPop(PerformanceEvent& event) noexcept {
        const auto read = readIndex_.load(std::memory_order_relaxed);
        const auto write = writeIndex_.load(std::memory_order_acquire);
        if (read == write) return false;
        event = events_[read & (kCapacity - 1)];
        readIndex_.store(read + 1, std::memory_order_release);
        return true;
    }

    [[nodiscard]] std::uint32_t droppedEvents() const noexcept {
        return droppedEvents_.load(std::memory_order_relaxed);
    }

    // Call only while producer and consumer are both stopped.
    void reset() noexcept {
        readIndex_.store(0, std::memory_order_relaxed);
        writeIndex_.store(0, std::memory_order_relaxed);
        droppedEvents_.store(0, std::memory_order_relaxed);
    }

private:
    static_assert((kCapacity & (kCapacity - 1)) == 0,
                  "Queue capacity must be a power of two");
    static_assert(std::is_trivially_copyable<PerformanceEvent>::value,
                  "Audio-thread queue entries must remain trivially copyable");

    alignas(64) std::atomic<std::uint32_t> readIndex_{0};
    alignas(64) std::atomic<std::uint32_t> writeIndex_{0};
    alignas(64) std::atomic<std::uint32_t> droppedEvents_{0};
    std::array<PerformanceEvent, kCapacity> events_{};
};

} // namespace hms::core
