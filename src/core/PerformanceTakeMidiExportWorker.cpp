#include "core/PerformanceTakeMidiExportWorker.h"

#include <cmath>
#include <utility>

namespace hms::core {

PerformanceTakeMidiExportWorker::~PerformanceTakeMidiExportWorker() {
    if (thread_.joinable()) thread_.join();
}

bool PerformanceTakeMidiExportWorker::start(
    PreRecordSessionResult take, std::filesystem::path destination) {
    const auto current = state_.load(std::memory_order_acquire);
    if (current == MidiExportState::Running || destination.empty()) return false;
    if (thread_.joinable()) thread_.join();

    take_ = std::move(take);
    arrangement_.clear();
    arrangementJob_ = false;
    destination_ = std::move(destination);
    summary_ = {};
    error_.store(MidiExportError::None, std::memory_order_relaxed);
    state_.store(MidiExportState::Running, std::memory_order_release);
    try {
        thread_ = std::thread(&PerformanceTakeMidiExportWorker::run, this);
    } catch (...) {
        error_.store(MidiExportError::WorkerException, std::memory_order_relaxed);
        state_.store(MidiExportState::Failed, std::memory_order_release);
        return false;
    }
    return true;
}


bool PerformanceTakeMidiExportWorker::startArrangement(
    std::vector<ArrangementTrack> arrangement, double sampleRate,
    double tempoBpm, std::filesystem::path destination) {
    const auto current = state_.load(std::memory_order_acquire);
    if (current == MidiExportState::Running || destination.empty() ||
        arrangement.empty() || !std::isfinite(sampleRate) ||
        sampleRate < 8000.0 || sampleRate > 384000.0 ||
        !std::isfinite(tempoBpm) || tempoBpm < 20.0 || tempoBpm > 300.0)
        return false;
    if (thread_.joinable()) thread_.join();

    take_ = {};
    arrangement_ = std::move(arrangement);
    arrangementSampleRate_ = sampleRate;
    arrangementTempoBpm_ = tempoBpm;
    arrangementJob_ = true;
    destination_ = std::move(destination);
    summary_ = {};
    error_.store(MidiExportError::None, std::memory_order_relaxed);
    state_.store(MidiExportState::Running, std::memory_order_release);
    try {
        thread_ = std::thread(&PerformanceTakeMidiExportWorker::run, this);
    } catch (...) {
        error_.store(MidiExportError::WorkerException, std::memory_order_relaxed);
        state_.store(MidiExportState::Failed, std::memory_order_release);
        return false;
    }
    return true;
}

MidiExportSnapshot PerformanceTakeMidiExportWorker::poll() const noexcept {
    MidiExportSnapshot snapshot;
    snapshot.state = state_.load(std::memory_order_acquire);
    if (snapshot.state == MidiExportState::Succeeded ||
        snapshot.state == MidiExportState::Failed) {
        snapshot.error = error_.load(std::memory_order_relaxed);
        snapshot.summary = summary_;
    }
    return snapshot;
}

bool PerformanceTakeMidiExportWorker::wait() noexcept {
    if (thread_.joinable()) thread_.join();
    return state_.load(std::memory_order_acquire) == MidiExportState::Succeeded;
}

void PerformanceTakeMidiExportWorker::run() noexcept {
    try {
        std::vector<std::uint8_t> bytes;
        StandardMidiFileSummary summary;
        const bool encoded = arrangementJob_
            ? PerformanceTakeMidiExporter::encodeArrangement(arrangement_,
                arrangementSampleRate_, arrangementTempoBpm_, bytes, summary)
            : PerformanceTakeMidiExporter::encode(take_, bytes, summary);
        if (!encoded) {
            error_.store(MidiExportError::EncodeFailed, std::memory_order_relaxed);
            state_.store(MidiExportState::Failed, std::memory_order_release);
            return;
        }
        if (!PerformanceTakeMidiExporter::writeFileAtomically(destination_, bytes)) {
            error_.store(MidiExportError::WriteFailed, std::memory_order_relaxed);
            state_.store(MidiExportState::Failed, std::memory_order_release);
            return;
        }
        summary_ = summary;
        state_.store(MidiExportState::Succeeded, std::memory_order_release);
    } catch (...) {
        error_.store(MidiExportError::WorkerException, std::memory_order_relaxed);
        state_.store(MidiExportState::Failed, std::memory_order_release);
    }
}

} // namespace hms::core
