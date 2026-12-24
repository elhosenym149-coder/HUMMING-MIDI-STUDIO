#pragma once

#include "core/PerformanceTakeMidiExporter.h"

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <thread>

namespace hms::core {

enum class MidiExportState : std::uint8_t {
    Idle, Running, Succeeded, Failed
};

enum class MidiExportError : std::uint8_t {
    None, InvalidRequest, EncodeFailed, WriteFailed, WorkerException
};

struct MidiExportSnapshot {
    MidiExportState state{MidiExportState::Idle};
    MidiExportError error{MidiExportError::None};
    StandardMidiFileSummary summary{};
};

// Owns a single offline export job. start() is called from a UI/control thread;
// encoding and disk I/O run on its private worker. poll() is lock-free and may
// be used by a UI timer. wait() and destruction may block and must never run
// on the audio process callback.
class PerformanceTakeMidiExportWorker {
public:
    PerformanceTakeMidiExportWorker() = default;
    ~PerformanceTakeMidiExportWorker();

    PerformanceTakeMidiExportWorker(const PerformanceTakeMidiExportWorker&) = delete;
    PerformanceTakeMidiExportWorker& operator=(const PerformanceTakeMidiExportWorker&) = delete;

    bool start(PreRecordSessionResult take, std::filesystem::path destination);
    // Exports a completed multi-lane arrangement on the same background worker.
    // This is separate from captured-Take export and requires explicit generated lanes.
    bool startArrangement(std::vector<ArrangementTrack> arrangement,
                          double sampleRate, double tempoBpm,
                          std::filesystem::path destination);
    [[nodiscard]] MidiExportSnapshot poll() const noexcept;
    bool wait() noexcept;

private:
    void run() noexcept;

    PreRecordSessionResult take_{};
    std::vector<ArrangementTrack> arrangement_{};
    double arrangementSampleRate_{48000.0};
    double arrangementTempoBpm_{120.0};
    bool arrangementJob_{false};
    std::filesystem::path destination_{};
    StandardMidiFileSummary summary_{};
    std::atomic<MidiExportState> state_{MidiExportState::Idle};
    std::atomic<MidiExportError> error_{MidiExportError::None};
    std::thread thread_{};
};

} // namespace hms::core
