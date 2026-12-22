#include "core/NoteSegmenter.h"

#include <algorithm>
#include <cmath>

namespace hms::core {

void NoteSegmenter::reset() noexcept {
    active_ = false;
    startSample_ = 0;
    lastVoicedSample_ = 0;
    pitchCentsSum_ = rawPitchCentsSum_ = 0.0;
    pitchCents_ = rawPitchCents_ = 0.0;
    confidenceSum_ = 0.0;
    confidenceCount_ = 0;
    peakRms_ = 0.0;
}

bool NoteSegmenter::closeNote(std::int64_t endSample, PerformanceTake& take) {
    if (!active_) return false;
    const auto duration = std::max<std::int64_t>(0, endSample - startSample_);
    bool appended = false;
    if (duration >= config_.minimumNoteSamples && confidenceCount_ > 0) {
        PerformanceEvent event{};
        event.kind = EventKind::Note;
        event.origin = EventOrigin::Detected;
        event.samplePosition = startSample_;
        event.durationSamples = static_cast<double>(duration);
        event.pitchCents = pitchCentsSum_ / confidenceCount_;
        event.rawPitchCents = rawPitchCentsSum_ / confidenceCount_;
        event.value = peakRms_;
        event.confidence = confidenceSum_ / static_cast<double>(confidenceCount_);
        const double normalized = config_.referenceRms > 0.0
            ? std::clamp(peakRms_ / config_.referenceRms, 0.0, 1.0) : 0.0;
        event.velocity = static_cast<std::uint8_t>(
            std::clamp(1.0 + normalized * 126.0, 1.0, 127.0));
        appended = take.append(event);
    }
    active_ = false;
    pitchCentsSum_ = rawPitchCentsSum_ = confidenceSum_ = 0.0;
    confidenceCount_ = 0;
    peakRms_ = 0.0;
    return appended;
}

bool NoteSegmenter::push(const hms::dsp::PitchEstimate& estimate,
                         std::int64_t samplePosition, PerformanceTake& take) {
    if (samplePosition < 0) return false;
    const bool valid = estimate.voiced &&
        std::isfinite(estimate.frequencyHz) && estimate.frequencyHz > 0.0 &&
        std::isfinite(estimate.confidence) &&
        estimate.confidence >= config_.minimumConfidence &&
        estimate.confidence <= 1.0 && std::isfinite(estimate.rms) && estimate.rms >= 0.0;
    if (!valid) {
        if (active_ && samplePosition - lastVoicedSample_ >= config_.releaseSamples)
            return closeNote(lastVoicedSample_ + config_.releaseSamples, take);
        return false;
    }

    const double rawCents = 6900.0 + 1200.0 * std::log2(estimate.frequencyHz / 440.0);
    if (!std::isfinite(rawCents)) return false;
    const double interpretedCents = config_.useCustomTuning
        ? hms::dsp::MaqamInterpreter::applyCents(rawCents, config_.tonicCents,
                                                config_.tuning, config_.correctionStrength)
        : rawCents;
    if (!std::isfinite(interpretedCents)) return false;

    bool appended = false;
    if (active_ && std::abs(interpretedCents - pitchCents_) >= config_.transitionCents)
        appended = closeNote(samplePosition, take);

    if (!active_) {
        active_ = true;
        startSample_ = samplePosition;
        pitchCentsSum_ = rawPitchCentsSum_ = 0.0;
        confidenceSum_ = 0.0;
        confidenceCount_ = 0;
        peakRms_ = 0.0;
    }
    lastVoicedSample_ = samplePosition;
    pitchCents_ = interpretedCents;
    rawPitchCents_ = rawCents;
    pitchCentsSum_ += interpretedCents;
    rawPitchCentsSum_ += rawCents;
    confidenceSum_ += estimate.confidence;
    ++confidenceCount_;
    peakRms_ = std::max(peakRms_, estimate.rms);
    return appended;
}

bool NoteSegmenter::flush(PerformanceTake& take) {
    return active_ && closeNote(lastVoicedSample_, take);
}

} // namespace hms::core
