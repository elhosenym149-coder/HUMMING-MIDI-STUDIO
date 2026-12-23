#pragma once

#include "core/PerformanceEventModel.h"
#include "dsp/PitchTracker.h"

#include <cstdint>

namespace hms::core {

// Worker-thread phrase/note segmentation. This class appends to a vector-backed
// take and therefore must never be called from the real-time audio callback.
class NoteSegmenter {
public:
    struct Config {
        double minimumConfidence{0.65};
        double transitionCents{85.0};
        std::int64_t releaseSamples{9600};
        std::int64_t minimumNoteSamples{4800};
        double referenceRms{0.12};
    };

    NoteSegmenter() noexcept = default;
    explicit NoteSegmenter(Config config) noexcept : config_(config) {}
    void reset() noexcept;
    bool push(const hms::dsp::PitchEstimate& estimate,
              std::int64_t samplePosition,
              PerformanceTake& take, double rawPitchCents = 0.0);
    bool flush(PerformanceTake& take);

private:
    bool closeNote(std::int64_t endSample, PerformanceTake& take);
    Config config_{};
    bool active_{false};
    std::int64_t startSample_{0};
    std::int64_t lastVoicedSample_{0};
    double pitchCents_{0.0};
    double rawPitchCents_{0.0};
    double confidenceSum_{0.0};
    std::uint32_t confidenceCount_{0};
    double peakRms_{0.0};
};

} // namespace hms::core
