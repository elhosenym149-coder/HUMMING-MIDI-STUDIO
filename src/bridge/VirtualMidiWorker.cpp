#include "bridge/VirtualMidiWorker.h"
#include "bridge/VirtualMidiOutput.h"
#include <chrono>
namespace hms::bridge {
VirtualMidiWorker::~VirtualMidiWorker() { stop(); }
bool VirtualMidiWorker::start(const std::wstring& portName) {
    if (running_.load(std::memory_order_acquire)) return true;
    if (thread_.joinable()) thread_.join();
    portName_ = portName.empty() ? L"HMS Virtual MIDI" : portName;
    running_.store(true, std::memory_order_release);
    try { thread_ = std::thread(&VirtualMidiWorker::run, this); }
    catch (...) { running_.store(false, std::memory_order_release); return false; }
    return true;
}
void VirtualMidiWorker::stop() noexcept {
    running_.store(false, std::memory_order_release);
    if (thread_.joinable()) thread_.join();
    connected_.store(false, std::memory_order_release);
}
bool VirtualMidiWorker::enqueue(const hms::core::MidiProjectionEvent& event) noexcept {
    if (!running_.load(std::memory_order_acquire) || !enabled_.load(std::memory_order_acquire)) return false;
    std::uint32_t packed = 0;
    if (!VirtualMidiOutput::encodeShortMessage(event, packed)) return false;
    (void)packed;
    const auto write = writeIndex_.load(std::memory_order_relaxed);
    const auto next = (write + 1) % kQueueCapacity;
    if (next == readIndex_.load(std::memory_order_acquire)) {
        dropped_.fetch_add(1, std::memory_order_relaxed);
        panicRequested_.store(true, std::memory_order_release);
        return false;
    }
    queue_[write] = event;
    writeIndex_.store(next, std::memory_order_release);
    return true;
}
bool VirtualMidiWorker::tryDequeue(hms::core::MidiProjectionEvent& event) noexcept {
    const auto read = readIndex_.load(std::memory_order_relaxed);
    if (read == writeIndex_.load(std::memory_order_acquire)) return false;
    event = queue_[read];
    readIndex_.store((read + 1) % kQueueCapacity, std::memory_order_release);
    return true;
}
void VirtualMidiWorker::discardPending() noexcept {
    readIndex_.store(writeIndex_.load(std::memory_order_acquire), std::memory_order_release);
}
void VirtualMidiWorker::run() noexcept {
    using clock = std::chrono::steady_clock;
    VirtualMidiOutput output;
    auto retryAt = clock::time_point::min();
    while (running_.load(std::memory_order_acquire)) {
        if (panicRequested_.exchange(false, std::memory_order_acq_rel)) {
            // A dropped NoteOff can otherwise leave a destination instrument hanging.
            // Clear queued events and reset every channel before resuming transport.
            if (output.isOpen()) {
                std::wstring error;
                (void)output.sendAllNotesOff(error);
            }
            discardPending();
        }
        if (!enabled_.load(std::memory_order_acquire)) {
            if (output.isOpen()) {
                std::wstring error;
                output.sendAllNotesOff(error);
                output.close();
            }
            connected_.store(false, std::memory_order_release);
            discardPending();
            std::this_thread::sleep_for(std::chrono::milliseconds(4));
            continue;
        }
        if (!output.isOpen()) {
            const auto now = clock::now();
            if (now >= retryAt) {
                std::wstring error;
                if (output.openByName(portName_, error)) {
                    output.sendAllNotesOff(error);
                    connected_.store(output.isOpen(), std::memory_order_release);
                }
                retryAt = now + std::chrono::milliseconds(500);
            }
            if (!output.isOpen()) {
                discardPending();
                std::this_thread::sleep_for(std::chrono::milliseconds(8));
                continue;
            }
        }
        hms::core::MidiProjectionEvent event{};
        if (tryDequeue(event)) {
            std::wstring error;
            if (!output.send(event, error)) {
                output.close();
                connected_.store(false, std::memory_order_release);
                discardPending();
                retryAt = clock::now() + std::chrono::milliseconds(500);
            }
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }
    if (output.isOpen()) {
        std::wstring error;
        output.sendAllNotesOff(error);
        output.close();
    }
    connected_.store(false, std::memory_order_release);
    discardPending();
}
} // namespace hms::bridge
