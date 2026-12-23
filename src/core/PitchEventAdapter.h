#pragma once

#include "core/PerformanceEventModel.h"
#include "dsp/PitchTracker.h"

#include <cmath>
#include <cstdint>

namespace hms::core {

// Converts a completed DSP pitch frame into the canonical, DAW-independent
// event stream. Call from an analysis/worker context, never the audio callback.
class PitchEventAdapter {
public:
    static bool appendEstimate(PerformanceTake& take,
                               const hms::dsp::PitchEstimate& estimate,
                               std::int64_t samplePosition,
                               double minimumConfidence = 0.0) {
        if (!estimate.voiced || !std::isfinite(estimate.frequencyHz) ||
            estimate.frequencyHz <= 0.0 || !std::isfinite(estimate.confidence) ||
            estimate.confidence < minimumConfidence ||
            !std::isfinite(minimumConfidence) || minimumConfidence < 0.0 ||
            minimumConfidence > 1.0) {
            return false;
        }

        PerformanceEvent event{};
        event.kind = EventKind::Pitch;
        event.origin = EventOrigin::Detected;
        event.samplePosition = samplePosition;
        event.pitchCents = 6900.0 + 1200.0 * std::log2(estimate.frequencyHz / 440.0);
        event.value = estimate.frequencyHz;
        event.confidence = estimate.confidence;
        event.rms = estimate.rms;
        return take.append(event);
    }
};

} // namespace hms::core
