#pragma once
#include "core/MidiExpressionProjector.h"
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string>
#include <thread>
namespace hms::bridge {
class VirtualMidiWorker {
public:
    static constexpr std::size_t kQueueCapacity = 2048;
    VirtualMidiWorker() = default;
    ~VirtualMidiWorker();
    VirtualMidiWorker(const VirtualMidiWorker&) = delete;
    VirtualMidiWorker& operator=(const VirtualMidiWorker&) = delete;
    bool start(const std::wstring& portName = L"HMS Virtual MIDI");
    void stop() noexcept;
    void setEnabled(bool enabled) noexcept { enabled_.store(enabled, std::memory_order_release); }
    bool enqueue(const hms::core::MidiProjectionEvent& event) noexcept;
    bool isConnected() const noexcept { return connected_.load(std::memory_order_acquire); }
    std::uint64_t droppedEvents() const noexcept { return dropped_.load(std::memory_order_relaxed); }
private:
    bool tryDequeue(hms::core::MidiProjectionEvent& event) noexcept;
    void run() noexcept;
    void discardPending() noexcept;
    std::array<hms::core::MidiProjectionEvent, kQueueCapacity> queue_{};
    std::atomic<std::size_t> readIndex_{0}, writeIndex_{0};
    std::atomic<bool> running_{false}, enabled_{false}, connected_{false};
    // If the bounded SPSC queue overflows, force an all-notes-off recovery on the worker.
    std::atomic<bool> panicRequested_{false};
    std::atomic<std::uint64_t> dropped_{0};
    std::wstring portName_{L"HMS Virtual MIDI"};
    std::thread thread_{};
};
} // namespace hms::bridge
