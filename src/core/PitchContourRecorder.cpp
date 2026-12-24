#include "core/PitchContourRecorder.h"

#include <cmath>

namespace hms::core {

bool PitchContourRecorder::push(const hms::dsp::PitchEstimate& estimate,
                                std::int64_t samplePosition,
                                PerformanceTake& take) {
    if (samplePosition < 0 || samplePosition <= lastSamplePosition_ ||
        config_.minimumFrameSpacing < 0 ||
        (lastSamplePosition_ >= 0 &&
         samplePosition - lastSamplePosition_ < config_.minimumFrameSpacing)) return false;
    if (!estimate.voiced || !std::isfinite(estimate.frequencyHz) ||
        estimate.frequencyHz <= 0.0 || !std::isfinite(estimate.confidence) ||
        estimate.confidence < config_.minimumConfidence || estimate.confidence > 1.0)
        return false;

    const double rawCents = 6900.0 + 1200.0 * std::log2(estimate.frequencyHz / 440.0);
    if (!std::isfinite(rawCents)) return false;

    const double interpretedHz = hms::dsp::MaqamInterpreter::apply(
        estimate.frequencyHz, config_.maqamIndex, config_.tonicPitchClass,
        config_.interpretationMode);
    if (!std::isfinite(interpretedHz) || interpretedHz <= 0.0) return false;
    const double interpretedCents = 6900.0 + 1200.0 * std::log2(interpretedHz / 440.0);
    if (!std::isfinite(interpretedCents)) return false;

    PerformanceEvent event{};
    event.kind = EventKind::Pitch;
    event.origin = EventOrigin::Detected;
    event.samplePosition = samplePosition;
    event.pitchCents = interpretedCents;
    event.rawPitchCents = rawCents;
    event.value = estimate.rms;
    event.confidence = estimate.confidence;
    if (!take.append(event)) return false;
    lastSamplePosition_ = samplePosition;
    return true;
}

} // namespace hms::core
