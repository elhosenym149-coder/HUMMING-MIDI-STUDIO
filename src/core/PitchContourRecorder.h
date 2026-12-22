#pragma once

#include "core/PerformanceEventModel.h"
#include "dsp/MaqamInterpreter.h"
#include "dsp/PitchTracker.h"

#include <cstdint>

namespace hms::core {

// Worker-thread recorder for the expressive pitch lane. One event is retained
// per accepted analysis frame so glides and vibrato are not flattened to a mean.
class PitchContourRecorder {
public:
    struct Config {
        double minimumConfidence{0.55};
        bool useCustomTuning{false};
        hms::dsp::MaqamTuning tuning{};
        double tonicCents{6900.0};
        double correctionStrength{0.35};
        std::int64_t minimumFrameSpacing{1};
    };

    PitchContourRecorder() noexcept = default;
    explicit PitchContourRecorder(Config config) noexcept : config_(config) {}
    void reset() noexcept { lastSamplePosition_ = -1; }
    bool push(const hms::dsp::PitchEstimate& estimate,
              std::int64_t samplePosition, PerformanceTake& take);

private:
    Config config_{};
    std::int64_t lastSamplePosition_{-1};
};

} // namespace hms::core
