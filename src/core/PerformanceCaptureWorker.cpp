#include "core/PerformanceCaptureWorker.h"
#include "core/NoteSegmenter.h"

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
        if (thread_.joinable()) thread_.join();
    }
}

bool PerformanceCaptureWorker::start(const PreRecordSessionConfig& config,
                                     double sampleRate, std::string takeName) {
    const auto currentState = state_.load(std::memory_order_acquire);
    if (thread_.joinable() ||
        (currentState != PerformanceCaptureWorkerState::Idle &&
         currentState != PerformanceCaptureWorkerState::Finished) ||
        !config.isValid() || !std::isfinite(sampleRate) ||
        sampleRate < 8000.0 || sampleRate > 384000.0) return false;
    queue_.reset();
    producersInFlight_.store(0, std::memory_order_relaxed);
    failed_.store(false, std::memory_order_relaxed);
    requestedTempoBpm_.store(config.tempoBpm, std::memory_order_relaxed);
    result_ = {};
    state_.store(PerformanceCaptureWorkerState::Starting, std::memory_order_release);
    try {
        thread_ = std::thread(&PerformanceCaptureWorker::run, this, config,
                              sampleRate, std::move(takeName));
    } catch (...) {
        state_.store(PerformanceCaptureWorkerState::Idle, std::memory_order_release);
        failed_.store(true, std::memory_order_release);
        return false;
    }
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

bool PerformanceCaptureWorker::setTempoBpm(double tempoBpm) noexcept {
    const auto current = state_.load(std::memory_order_acquire);
    if (!std::isfinite(tempoBpm) || tempoBpm < 20.0 || tempoBpm > 300.0 ||
        current == PerformanceCaptureWorkerState::Idle ||
        current == PerformanceCaptureWorkerState::Finished) return false;
    requestedTempoBpm_.store(tempoBpm, std::memory_order_release);
    return true;
}

bool PerformanceCaptureWorker::stop(PreRecordSessionResult& result) {
    auto current = state_.load(std::memory_order_acquire);
    while (current == PerformanceCaptureWorkerState::Starting ||
           current == PerformanceCaptureWorkerState::Recording) {
        if (state_.compare_exchange_weak(current, PerformanceCaptureWorkerState::Stopping,
                std::memory_order_acq_rel, std::memory_order_acquire)) break;
    }
    if (!thread_.joinable()) return false;
    while (producersInFlight_.load(std::memory_order_acquire) != 0)
        std::this_thread::yield();
    thread_.join();
    if (state_.load(std::memory_order_acquire) != PerformanceCaptureWorkerState::Finished ||
        failed_.load(std::memory_order_acquire)) return false;
    result = std::move(result_);
    return true;
}

void PerformanceCaptureWorker::run(PreRecordSessionConfig config, double sampleRate,
                                   std::string takeName) noexcept {
    try {
        PreRecordSessionEngine session;
        if (!session.prepare(config, sampleRate, std::move(takeName)) || !session.start()) {
            failed_.store(true, std::memory_order_release);
            state_.store(PerformanceCaptureWorkerState::Finished, std::memory_order_release);
            return;
        }
        NoteSegmenter::Config segmentConfig{};
        segmentConfig.releaseSamples = static_cast<std::int64_t>(sampleRate * 0.08);
        segmentConfig.minimumNoteSamples = static_cast<std::int64_t>(sampleRate * 0.04);
        NoteSegmenter segmenter(segmentConfig);
        PerformanceTake completedNotes;
        completedNotes.sampleRate = sampleRate;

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

        auto expected = PerformanceCaptureWorkerState::Starting;
        (void)state_.compare_exchange_strong(expected, PerformanceCaptureWorkerState::Recording,
                std::memory_order_acq_rel, std::memory_order_acquire);
        double appliedTempoBpm = config.tempoBpm;
        for (;;) {
            const double requestedTempo = requestedTempoBpm_.load(std::memory_order_acquire);
            if (requestedTempo != appliedTempoBpm && session.setTempoBpm(requestedTempo))
                appliedTempoBpm = requestedTempo;
            bool consumedAny = false;
            PerformanceEvent event{};
            while (queue_.tryPop(event)) {
                consumedAny = true;
                consume(event);
            }
            if (state_.load(std::memory_order_acquire) == PerformanceCaptureWorkerState::Stopping &&
                producersInFlight_.load(std::memory_order_acquire) == 0) {
                if (!queue_.tryPop(event)) break;
                consume(event);
                continue;
            }
            if (!consumedAny) std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        const double finalTempo = requestedTempoBpm_.load(std::memory_order_acquire);
        if (finalTempo != appliedTempoBpm) (void)session.setTempoBpm(finalTempo);
        (void)segmenter.flush(completedNotes);
        appendCompletedNotes(session, completedNotes);
        PreRecordSessionResult completed;
        if (!session.finish(completed)) failed_.store(true, std::memory_order_release);
        else {
            completed.droppedEventCount = queue_.droppedEvents();
            result_ = std::move(completed);
        }
    } catch (...) {
        failed_.store(true, std::memory_order_release);
    }
    state_.store(PerformanceCaptureWorkerState::Finished, std::memory_order_release);
}
} // namespace hms::core
