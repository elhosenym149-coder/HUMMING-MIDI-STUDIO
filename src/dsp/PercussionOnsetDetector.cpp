#include "dsp/PercussionOnsetDetector.h"

#include <algorithm>
#include <cmath>

namespace hms::dsp {

void PercussionOnsetDetector::setSampleRate(double sampleRateHz) noexcept {
    if (std::isfinite(sampleRateHz) && sampleRateHz >= 8000.0 && sampleRateHz <= 384000.0)
        sampleRateHz_ = sampleRateHz;
    lowAlpha_ = 1.0 - std::exp(-2.0 * 3.14159265358979323846 * 150.0 / sampleRateHz_);
    midAlpha_ = 1.0 - std::exp(-2.0 * 3.14159265358979323846 * 2000.0 / sampleRateHz_);
    reset();
}

void PercussionOnsetDetector::reset() noexcept {
    lowPass150_ = 0.0;
    lowPass2k_ = 0.0;
    fastEnergy_ = 0.0;
    slowEnergy_ = 0.0;
    lowEnergy_ = 0.0;
    midEnergy_ = 0.0;
    highEnergy_ = 0.0;
    cooldownSamples_ = 0;
    pendingSamples_ = 0;
    onsetPending_ = false;
    armed_ = true;
}

bool PercussionOnsetDetector::pushSample(double sample, PercussionHit& hit) noexcept {
    if (!std::isfinite(sample)) sample = 0.0;
    sample = std::clamp(sample, -1.0, 1.0);

    lowPass150_ += lowAlpha_ * (sample - lowPass150_);
    lowPass2k_ += midAlpha_ * (sample - lowPass2k_);

    const double low = lowPass150_;
    const double mid = lowPass2k_ - lowPass150_;
    const double high = sample - lowPass2k_;
    const double square = sample * sample;
    constexpr double fastAlpha = 0.015;
    constexpr double slowAlpha = 0.00012;
    constexpr double bandAlpha = 0.01;
    fastEnergy_ += fastAlpha * (square - fastEnergy_);
    slowEnergy_ += slowAlpha * (square - slowEnergy_);
    lowEnergy_ += bandAlpha * (low * low - lowEnergy_);
    midEnergy_ += bandAlpha * (mid * mid - midEnergy_);
    highEnergy_ += bandAlpha * (high * high - highEnergy_);

    if (cooldownSamples_ > 0) --cooldownSamples_;
    const double releaseThreshold = std::max(1.0e-7, slowEnergy_ * 1.4);
    if (fastEnergy_ < releaseThreshold) armed_ = true;

    const double onsetThreshold = std::max(8.0e-5, slowEnergy_ * 3.0);
    if (!onsetPending_) {
        if (!armed_ || cooldownSamples_ != 0 || fastEnergy_ < onsetThreshold)
            return false;
        // Wait briefly for the low/mid/high energy estimates to settle before
        // assigning a drum class; this avoids classifying every transient as a hat.
        onsetPending_ = true;
        pendingSamples_ = static_cast<std::size_t>(sampleRateHz_ * 0.008);
        armed_ = false;
        return false;
    }
    if (pendingSamples_ > 0 && --pendingSamples_ > 0) return false;
    onsetPending_ = false;

    const double bandTotal = lowEnergy_ + midEnergy_ + highEnergy_ + 1.0e-12;
    const double lowRatio = lowEnergy_ / bandTotal;
    const double highRatio = highEnergy_ / bandTotal;
    if (lowRatio >= 0.55) hit.midiNote = 36;       // GM Bass Drum 1
    else if (highRatio >= 0.45) hit.midiNote = 42; // GM Closed Hi-Hat
    else hit.midiNote = 38;                        // GM Acoustic Snare

    hit.velocity = std::clamp(
        40 + static_cast<int>(std::lround(std::sqrt(fastEnergy_) * 220.0)), 1, 127);
    hit.confidence = std::clamp(
        (fastEnergy_ - onsetThreshold) / (fastEnergy_ + 1.0e-9), 0.0, 1.0);
    cooldownSamples_ = static_cast<std::size_t>(sampleRateHz_ * 0.08);
    armed_ = false;
    return true;
}

} // namespace hms::dsp
