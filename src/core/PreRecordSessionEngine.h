#pragma once

#include "core/PreRecordSessionConfig.h"

#include <cstdint>
#include <string>

namespace hms::core {

enum class PreRecordSessionState : std::uint8_t {
    Empty, Ready, Recording, Completed
};

// The selected setup travels with both versions of the take for later review/export.
struct PreRecordSessionResult {
    PreRecordSessionConfig config{};
    PerformanceTake rawTake{};
    PerformanceTake refinedTake{};
    PerformanceQuantizeSummary quantizeSummary{};
    // Number of event pushes rejected because the real-time queue was full.
    std::uint32_t droppedEventCount{0};
};

// Worker-side take lifecycle. This class is deliberately not real-time safe:
// prepare/append/finish may copy or grow vectors and must not be called from
// the VST3 audio callback. A capture worker owns one session instance.
class PreRecordSessionEngine {
public:
    bool prepare(const PreRecordSessionConfig& config, double sampleRate,
                 std::string takeName = "HMS Take");
    bool start(std::int64_t startSamplePosition = 0);
    bool append(const PerformanceEvent& event);
    bool finish(PreRecordSessionResult& result);
    bool setTempoBpm(double tempoBpm) noexcept;
    bool cancel();

    void reset() noexcept;

    [[nodiscard]] PreRecordSessionState state() const noexcept { return state_; }
    [[nodiscard]] const PreRecordSessionConfig& config() const noexcept { return config_; }
    [[nodiscard]] const PerformanceTake& capturedTake() const noexcept { return take_; }

private:
    static const char* sourceName(CaptureSource source) noexcept;

    PreRecordSessionConfig config_{};
    PerformanceTake take_{};
    PreRecordSessionState state_{PreRecordSessionState::Empty};
    std::int64_t startSamplePosition_{0};
};

} // namespace hms::core
