#pragma once

#include "core/PerformanceEventQueue.h"
#include "core/PreRecordSessionEngine.h"
#include "core/PreRecordSessionConfig.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace hms::core {

enum class PerformanceCaptureWorkerState : std::uint8_t {
    Idle, Starting, Recording, Stopping, Finished
};

// One SPSC producer (the VST3 process thread), one worker consumer.
// The worker thread stays alive for the plugin's active lifetime; capture
// boundaries are commands so starting/stopping a take never creates/joins a
// thread or performs file/vector work in the audio callback.
class PerformanceCaptureWorker {
public:
    PerformanceCaptureWorker() = default;
    ~PerformanceCaptureWorker();

    PerformanceCaptureWorker(const PerformanceCaptureWorker&) = delete;
    PerformanceCaptureWorker& operator=(const PerformanceCaptureWorker&) = delete;

    bool start(const PreRecordSessionConfig& config, double sampleRate,
               std::string takeName = "HMS Take", bool initiallyCapturing = true);
    [[nodiscard]] bool enqueue(const PerformanceEvent& event) noexcept;
    [[nodiscard]] bool requestCapture(bool enabled) noexcept;
    bool setTempoBpm(double tempoBpm) noexcept;
    // Lock-free mailbox: values are applied by the worker only when a new Take begins.
    void setNextTakeOptions(int maqamIndex, int tonic, int correctionMode,
                            int performanceSource, int targetInstrument,
                            int midiChannel) noexcept;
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
    // UI/controller threads may take a consistent copy while the service is
    // active. This method is never called by the audio process callback.
    [[nodiscard]] std::vector<PreRecordSessionResult> snapshotCompletedTakes() const;
    // Read only after stop() has joined the worker thread.
    [[nodiscard]] const std::vector<PreRecordSessionResult>& completedTakes() const noexcept {
        return completedTakes_;
    }

private:
    static constexpr std::uint32_t kCommandCapacity = 32;
    void run(PreRecordSessionConfig config, double sampleRate,
             std::string takeName) noexcept;
    [[nodiscard]] bool popCommand(bool& capture) noexcept;

    PerformanceEventQueue queue_{};
    std::thread thread_{};
    std::atomic<PerformanceCaptureWorkerState> state_{PerformanceCaptureWorkerState::Idle};
    std::atomic<std::uint32_t> producersInFlight_{0};
    std::atomic<bool> failed_{false};
    std::atomic<bool> shutdownRequested_{false};
    std::atomic<bool> serviceRunning_{false};
    std::atomic<bool> desiredCapture_{false};
    std::atomic<double> requestedTempoBpm_{120.0};
    std::atomic<bool> hasPendingTakeOptions_{false};
    std::atomic<int> pendingMaqamIndex_{0};
    std::atomic<int> pendingTonic_{0};
    std::atomic<int> pendingCorrectionMode_{1};
    std::atomic<int> pendingPerformanceSource_{1};
    std::atomic<int> pendingTargetInstrument_{0};
    std::atomic<int> pendingMidiChannel_{0};
    std::array<std::uint8_t, kCommandCapacity> commands_{};
    std::atomic<std::uint32_t> commandRead_{0};
    std::atomic<std::uint32_t> commandWrite_{0};
    PreRecordSessionResult result_{};
    mutable std::mutex completedTakesMutex_{};
    std::vector<PreRecordSessionResult> completedTakes_{};
};

} // namespace hms::core
