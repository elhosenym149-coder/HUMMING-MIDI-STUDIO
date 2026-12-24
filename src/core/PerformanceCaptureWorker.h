#pragma once

#include "core/PerformanceEventQueue.h"
#include "core/PreRecordSessionEngine.h"

#include <atomic>
#include <cstdint>
#include <string>
#include <thread>

namespace hms::core {

enum class PerformanceCaptureWorkerState : std::uint8_t {
    Idle, Starting, Recording, Stopping, Finished
};

// One SPSC producer (the VST3 process thread), one worker consumer.
// start/stop are control-thread operations. enqueue is bounded and allocation-free.
class PerformanceCaptureWorker {
public:
    PerformanceCaptureWorker() = default;
    ~PerformanceCaptureWorker();

    PerformanceCaptureWorker(const PerformanceCaptureWorker&) = delete;
    PerformanceCaptureWorker& operator=(const PerformanceCaptureWorker&) = delete;

    bool start(const PreRecordSessionConfig& config, double sampleRate,
               std::string takeName = "HMS Take");
    [[nodiscard]] bool enqueue(const PerformanceEvent& event) noexcept;
    bool setTempoBpm(double tempoBpm) noexcept;
    bool stop(PreRecordSessionResult& result);

    [[nodiscard]] PerformanceCaptureWorkerState state() const noexcept {
        return state_.load(std::memory_order_acquire);
    }
    [[nodiscard]] std::uint32_t droppedEventCount() const noexcept {
        return queue_.droppedEvents();
    }
    [[nodiscard]] bool failed() const noexcept {
        return failed_.load(std::memory_order_acquire);
    }

private:
    void run(PreRecordSessionConfig config, double sampleRate,
             std::string takeName) noexcept;

    PerformanceEventQueue queue_{};
    std::thread thread_{};
    std::atomic<PerformanceCaptureWorkerState> state_{PerformanceCaptureWorkerState::Idle};
    std::atomic<std::uint32_t> producersInFlight_{0};
    std::atomic<bool> failed_{false};
    std::atomic<double> requestedTempoBpm_{120.0};
    PreRecordSessionResult result_{};
};

} // namespace hms::core
