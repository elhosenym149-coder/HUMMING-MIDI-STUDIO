#include "core/PerformanceCaptureWorker.h"
#include "core/NoteSegmenter.h"
#include "core/InstrumentProfileCatalog.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace hms::core {
namespace {
void appendCompletedNotes(PreRecordSessionEngine& session, PerformanceTake& notes) {
    for (const auto& note : notes.events) {
        if (!session.append(note)) throw std::runtime_error("Could not append segmented note");
    }
    notes.events.clear();
}
}

PerformanceCaptureWorker::~PerformanceCaptureWorker() {
    if (thread_.joinable()) {
        PreRecordSessionResult ignored;
        (void)stop(ignored);
    }
}

std::vector<PreRecordSessionResult>
PerformanceCaptureWorker::snapshotCompletedTakes() const {
    std::lock_guard<std::mutex> lock(completedTakesMutex_);
    return completedTakes_;
}

bool PerformanceCaptureWorker::start(const PreRecordSessionConfig& config,
                                     double sampleRate, std::string takeName,
                                     bool initiallyCapturing) {
    const auto currentState = state_.load(std::memory_order_acquire);
    if (thread_.joinable() ||
        (currentState != PerformanceCaptureWorkerState::Idle &&
         currentState != PerformanceCaptureWorkerState::Finished) ||
        !config.isValid() || !std::isfinite(sampleRate) ||
        sampleRate < 8000.0 || sampleRate > 384000.0) return false;

    queue_.reset();
    producersInFlight_.store(0, std::memory_order_relaxed);
    failed_.store(false, std::memory_order_relaxed);
    shutdownRequested_.store(false, std::memory_order_relaxed);
    desiredCapture_.store(initiallyCapturing, std::memory_order_relaxed);
    requestedTempoBpm_.store(config.tempoBpm, std::memory_order_relaxed);
    commandRead_.store(0, std::memory_order_relaxed);
    commandWrite_.store(initiallyCapturing ? 1u : 0u, std::memory_order_relaxed);
    if (initiallyCapturing) commands_[0] = 1u;
    result_ = {};
    {
        std::lock_guard<std::mutex> lock(completedTakesMutex_);
        completedTakes_.clear();
    }
    state_.store(initiallyCapturing ? PerformanceCaptureWorkerState::Starting
                                    : PerformanceCaptureWorkerState::Idle,
                 std::memory_order_release);
    try {
        thread_ = std::thread(&PerformanceCaptureWorker::run, this, config,
                              sampleRate, std::move(takeName));
    } catch (...) {
        state_.store(PerformanceCaptureWorkerState::Idle, std::memory_order_release);
        failed_.store(true, std::memory_order_release);
        return false;
    }
    serviceRunning_.store(true, std::memory_order_release);
    return true;
}

bool PerformanceCaptureWorker::enqueue(const PerformanceEvent& event) noexcept {
    if (state_.load(std::memory_order_acquire) != PerformanceCaptureWorkerState::Recording)
        return false;
    producersInFlight_.fetch_add(1, std::memory_order_acq_rel);
    if (state_.load(std::memory_order_acquire) != PerformanceCaptureWorkerState::Recording) {
        producersInFlight_.fetch_sub(1, std::memory_order_release);
        return false;
    }
    const bool accepted = queue_.tryPush(event);
    producersInFlight_.fetch_sub(1, std::memory_order_release);
    return accepted;
}

bool PerformanceCaptureWorker::requestCapture(bool enabled) noexcept {
    if (!serviceRunning_.load(std::memory_order_acquire) ||
        shutdownRequested_.load(std::memory_order_acquire))
        return false;
    if (desiredCapture_.load(std::memory_order_acquire) == enabled) return true;
    const auto write = commandWrite_.load(std::memory_order_relaxed);
    const auto read = commandRead_.load(std::memory_order_acquire);
    if (write - read >= kCommandCapacity) {
        failed_.store(true, std::memory_order_release);
        return false;
    }
    desiredCapture_.store(enabled, std::memory_order_relaxed);
    state_.store(enabled ? PerformanceCaptureWorkerState::Starting
                         : PerformanceCaptureWorkerState::Stopping,
                 std::memory_order_release);
    commands_[write % kCommandCapacity] = enabled ? 1u : 0u;
    commandWrite_.store(write + 1u, std::memory_order_release);
    return true;
}

bool PerformanceCaptureWorker::setTempoBpm(double tempoBpm) noexcept {
    const auto current = state_.load(std::memory_order_acquire);
    if (!std::isfinite(tempoBpm) || tempoBpm < 20.0 || tempoBpm > 300.0 ||
        current == PerformanceCaptureWorkerState::Finished) return false;
    requestedTempoBpm_.store(tempoBpm, std::memory_order_release);
    return true;
}

void PerformanceCaptureWorker::setNextTakeOptions(
    int maqamIndex, int tonic, int correctionMode, int performanceSource,
    int targetInstrument, int midiChannel) noexcept {
    const auto maqam = static_cast<std::uint32_t>(std::clamp(maqamIndex, 0, 7));
    const auto key = static_cast<std::uint32_t>(std::clamp(tonic, 0, 11));
    const auto correction = static_cast<std::uint32_t>(std::clamp(correctionMode, 0, 2));
    const auto source = static_cast<std::uint32_t>(std::clamp(performanceSource, 0, 4));
    const auto target = static_cast<std::uint32_t>(std::clamp(targetInstrument, 0, 43));
    const auto channel = static_cast<std::uint32_t>(std::clamp(midiChannel, 0, 15));
    const std::uint32_t packed = maqam | (key << 3) | (correction << 7) |
        (source << 9) | (target << 12) | (channel << 18);
    pendingTakeOptions_.store(packed, std::memory_order_relaxed);
    hasPendingTakeOptions_.store(true, std::memory_order_release);
}

bool PerformanceCaptureWorker::popCommand(bool& capture) noexcept {
    const auto read = commandRead_.load(std::memory_order_relaxed);
    const auto write = commandWrite_.load(std::memory_order_acquire);
    if (read == write) return false;
    capture = commands_[read % kCommandCapacity] != 0;
    commandRead_.store(read + 1u, std::memory_order_release);
    return true;
}

bool PerformanceCaptureWorker::stop(PreRecordSessionResult& result) {
    if (!thread_.joinable()) return false;
    shutdownRequested_.store(true, std::memory_order_release);
    state_.store(PerformanceCaptureWorkerState::Stopping, std::memory_order_release);
    while (producersInFlight_.load(std::memory_order_acquire) != 0)
        std::this_thread::yield();
    thread_.join();
    serviceRunning_.store(false, std::memory_order_release);
    if (state_.load(std::memory_order_acquire) != PerformanceCaptureWorkerState::Finished ||
        failed_.load(std::memory_order_acquire) || completedTakes_.empty()) return false;
    result = result_;
    return true;
}

void PerformanceCaptureWorker::run(PreRecordSessionConfig config, double sampleRate,
                                   std::string takeName) noexcept {
    try {
        PreRecordSessionEngine session;
        NoteSegmenter::Config segmentConfig{};
        segmentConfig.releaseSamples = static_cast<std::int64_t>(sampleRate * 0.08);
        segmentConfig.minimumNoteSamples = static_cast<std::int64_t>(sampleRate * 0.04);
        NoteSegmenter segmenter(segmentConfig);
        PerformanceTake completedNotes;
        completedNotes.sampleRate = sampleRate;
        bool sessionActive = false;
        std::uint32_t takeNumber = 0;
        double appliedTempoBpm = config.tempoBpm;
        const auto instrumentCatalog = InstrumentProfileCatalog::builtIn();

        auto beginTake = [&]() {
            queue_.reset();
            const double tempo = requestedTempoBpm_.load(std::memory_order_acquire);
            config.tempoBpm = tempo;
            config.quantize.tempoBpm = tempo;
            if (hasPendingTakeOptions_.load(std::memory_order_acquire)) {
                const auto packed = pendingTakeOptions_.load(std::memory_order_relaxed);
                config.maqamIndex = static_cast<int>(packed & 0x7u);
                config.tonic = static_cast<int>((packed >> 3) & 0xFu);
                config.correctionMode = static_cast<PitchCorrectionMode>((packed >> 7) & 0x3u);
                config.performanceSource = static_cast<PerformanceSource>((packed >> 9) & 0x7u);
                const int target = static_cast<int>((packed >> 12) & 0x3Fu);
                const auto channel = static_cast<std::uint8_t>((packed >> 18) & 0xFu);
                if (!config.instruments.empty()) {
                    if (target >= 2 && static_cast<std::size_t>(target - 2) < instrumentCatalog.size())
                        config.instruments.front() = instrumentCatalog[static_cast<std::size_t>(target - 2)];
                    config.instruments.front().midiChannel = channel;
                }
            }
            const std::string name = takeNumber == 0 ? takeName
                : takeName + " " + std::to_string(takeNumber + 1);
            if (!session.prepare(config, sampleRate, name) || !session.start())
                throw std::runtime_error("Could not start capture take");
            ++takeNumber;
            segmenter.reset();
            completedNotes = {};
            completedNotes.sampleRate = sampleRate;
            appliedTempoBpm = tempo;
            sessionActive = true;
            state_.store(PerformanceCaptureWorkerState::Recording, std::memory_order_release);
        };

        auto consume = [&](const PerformanceEvent& event) {
            if (!session.append(event)) {
                failed_.store(true, std::memory_order_relaxed);
                return;
            }
            if (event.kind != EventKind::Pitch) return;
            hms::dsp::PitchEstimate estimate{};
            estimate.voiced = event.confidence >= segmentConfig.minimumConfidence;
            estimate.frequencyHz = 440.0 * std::pow(2.0, (event.pitchCents - 6900.0) / 1200.0);
            estimate.confidence = event.confidence;
            estimate.rms = event.rms;
            if (segmenter.push(estimate, event.samplePosition, completedNotes, event.rawPitchCents))
                appendCompletedNotes(session, completedNotes);
        };

        auto finishTake = [&]() {
            while (producersInFlight_.load(std::memory_order_acquire) != 0)
                std::this_thread::yield();
            PerformanceEvent event{};
            while (queue_.tryPop(event)) consume(event);
            const double finalTempo = requestedTempoBpm_.load(std::memory_order_acquire);
            if (finalTempo != appliedTempoBpm) (void)session.setTempoBpm(finalTempo);
            (void)segmenter.flush(completedNotes);
            appendCompletedNotes(session, completedNotes);
            PreRecordSessionResult completed;
            if (!session.finish(completed)) {
                failed_.store(true, std::memory_order_release);
            } else {
                completed.droppedEventCount = queue_.droppedEvents();
                result_ = completed;
                {
                    std::lock_guard<std::mutex> lock(completedTakesMutex_);
                    completedTakes_.push_back(std::move(completed));
                }
            }
            sessionActive = false;
            if (!shutdownRequested_.load(std::memory_order_acquire)) {
                state_.store(desiredCapture_.load(std::memory_order_acquire)
                    ? PerformanceCaptureWorkerState::Starting
                    : PerformanceCaptureWorkerState::Idle, std::memory_order_release);
            }
        };

        for (;;) {
            bool command = false;
            bool hasCommand = false;
            while ((hasCommand = popCommand(command))) {
                if (command && !sessionActive) beginTake();
                else if (!command && sessionActive) {
                    state_.store(PerformanceCaptureWorkerState::Stopping, std::memory_order_release);
                    finishTake();
                }
            }

            if (sessionActive) {
                const double requestedTempo = requestedTempoBpm_.load(std::memory_order_acquire);
                if (requestedTempo != appliedTempoBpm && session.setTempoBpm(requestedTempo))
                    appliedTempoBpm = requestedTempo;
                bool consumedAny = false;
                PerformanceEvent event{};
                while (queue_.tryPop(event)) {
                    consumedAny = true;
                    consume(event);
                }
                if (!consumedAny) std::this_thread::sleep_for(std::chrono::milliseconds(1));
            } else if (!shutdownRequested_.load(std::memory_order_acquire)) {
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }

            if (shutdownRequested_.load(std::memory_order_acquire)) {
                if (sessionActive) finishTake();
                break;
            }
        }
    } catch (...) {
        failed_.store(true, std::memory_order_release);
    }
    state_.store(PerformanceCaptureWorkerState::Finished, std::memory_order_release);
}

} // namespace hms::core
