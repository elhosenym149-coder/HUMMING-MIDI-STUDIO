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
        int maqamIndex{0};
        int tonicPitchClass{9}; // A; matches the 6900-cent reference pitch.
        hms::dsp::InterpretationMode interpretationMode{
            hms::dsp::InterpretationMode::Expressive};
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
