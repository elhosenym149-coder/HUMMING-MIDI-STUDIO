#include "core/PitchContourRecorder.h"

#include <cmath>

namespace hms::core {

bool PitchContourRecorder::push(const hms::dsp::PitchEstimate& estimate,
                                std::int64_t samplePosition,
                                PerformanceTake& take) {
    if (samplePosition < 0 || samplePosition <= lastSamplePosition_ ||
        (lastSamplePosition_ >= 0 &&
         samplePosition - lastSamplePosition_ < config_.minimumFrameSpacing)) return false;
    if (!estimate.voiced || !std::isfinite(estimate.frequencyHz) ||
        estimate.frequencyHz <= 0.0 || !std::isfinite(estimate.confidence) ||
        estimate.confidence < config_.minimumConfidence || estimate.confidence > 1.0)
        return false;

    const double rawCents = 6900.0 + 1200.0 * std::log2(estimate.frequencyHz / 440.0);
    if (!std::isfinite(rawCents)) return false;
    const double interpretedCents = config_.useCustomTuning
        ? hms::dsp::MaqamInterpreter::applyCents(rawCents, config_.tonicCents,
                                                config_.tuning, config_.correctionStrength)
        : rawCents;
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
