#include "dsp/PitchTracker.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace hms::dsp {
namespace {
double parabolicOffset(double left, double center, double right) noexcept {
    const double denominator = left - 2.0 * center + right;
    if (std::abs(denominator) < 1.0e-12) return 0.0;
    return std::clamp(0.5 * (left - right) / denominator, -1.0, 1.0);
}
} // namespace

void PitchTracker::setSampleRate(double sampleRateHz) noexcept {
    if (std::isfinite(sampleRateHz) && sampleRateHz > 0.0) {
        sampleRateHz_ = sampleRateHz;
        reset();
    }
}

void PitchTracker::setFrequencyRange(double minimumHz, double maximumHz) noexcept {
    if (!std::isfinite(minimumHz) || !std::isfinite(maximumHz) ||
        minimumHz < 20.0 || maximumHz <= minimumHz || maximumHz > 5000.0) return;
    minimumFrequencyHz_ = minimumHz;
    maximumFrequencyHz_ = maximumHz;
    reset();
}

void PitchTracker::reset() noexcept {
    ring_.fill(0.0);
    orderedFrame_.fill(0.0);
    difference_.fill(0.0);
    normalized_.fill(1.0);
    writeIndex_ = 0;
    samplesSinceAnalysis_ = 0;
    samplesCollected_ = 0;
}

std::size_t PitchTracker::decimation() const noexcept {
    return sampleRateHz_ > 96000.0 ? 4 : (sampleRateHz_ > 48000.0 ? 2 : 1);
}

std::size_t PitchTracker::latencySamples() const noexcept {
    return kAnalysisFrameSize * decimation();
}

bool PitchTracker::pushSample(double sample, double minimumRms,
                              PitchEstimate& estimateOut) noexcept {
    if (!std::isfinite(sample)) sample = 0.0;
    ring_[writeIndex_] = sample;
    writeIndex_ = (writeIndex_ + 1) % kRingSize;
    samplesCollected_ = std::min(samplesCollected_ + 1, kRingSize);

    const std::size_t factor = decimation();
    ++samplesSinceAnalysis_;
    if (samplesCollected_ < kAnalysisFrameSize * factor ||
        samplesSinceAnalysis_ < kHopSize * factor) {
        return false;
    }

    samplesSinceAnalysis_ = 0;
    estimateOut = estimate(minimumRms);
    return true;
}

PitchEstimate PitchTracker::estimate(double minimumRms) noexcept {
    PitchEstimate result{};
    const std::size_t factor = decimation();
    constexpr std::size_t frameSize = kAnalysisFrameSize;
    const double effectiveRate = sampleRateHz_ / static_cast<double>(factor);
    const std::size_t frameStart =
        (writeIndex_ + kRingSize - frameSize * factor) % kRingSize;

    double energy = 0.0;
    for (std::size_t i = 0; i < frameSize; ++i) {
        const double value = ring_[(frameStart + i * factor) % kRingSize];
        orderedFrame_[i] = value;
        energy += value * value;
    }

    result.rms = std::sqrt(energy / static_cast<double>(frameSize));
    if (result.rms < minimumRms) return result;

    const auto minLag = static_cast<std::size_t>(
        std::max(2.0, std::floor(effectiveRate / maximumFrequencyHz_)));
    const auto maxLag = static_cast<std::size_t>(
        std::ceil(effectiveRate / minimumFrequencyHz_));
    if (maxLag >= frameSize / 2 || minLag >= maxLag) return result;

    const std::size_t comparisonSize = frameSize - maxLag;
    difference_.fill(0.0);
    normalized_.fill(1.0);
    for (std::size_t lag = 1; lag <= maxLag; ++lag) {
        double sum = 0.0;
        for (std::size_t i = 0; i < comparisonSize; ++i) {
            const double delta = orderedFrame_[i] - orderedFrame_[i + lag];
            sum += delta * delta;
        }
        difference_[lag] = sum;
    }

    double runningSum = 0.0;
    for (std::size_t lag = 1; lag <= maxLag; ++lag) {
        runningSum += difference_[lag];
        if (runningSum > std::numeric_limits<double>::epsilon()) {
            normalized_[lag] = difference_[lag] * static_cast<double>(lag) / runningSum;
        }
    }

    std::size_t selectedLag = 0;
    for (std::size_t lag = minLag; lag <= maxLag; ++lag) {
        if (normalized_[lag] < kYinThreshold) {
            selectedLag = lag;
            while (selectedLag < maxLag &&
                   normalized_[selectedLag + 1] < normalized_[selectedLag]) {
                ++selectedLag;
            }
            break;
        }
    }
    if (selectedLag == 0) {
        selectedLag = minLag;
        for (std::size_t lag = minLag + 1; lag <= maxLag; ++lag) {
            if (normalized_[lag] < normalized_[selectedLag]) selectedLag = lag;
        }
    }

    const double score = normalized_[selectedLag];
    if (!std::isfinite(score) || score > kMaximumAcceptedCmnd) return result;

    double offset = 0.0;
    if (selectedLag > 1 && selectedLag < maxLag) {
        offset = parabolicOffset(normalized_[selectedLag - 1],
                                 normalized_[selectedLag],
                                 normalized_[selectedLag + 1]);
    }

    const double period = static_cast<double>(selectedLag) + offset;
    result.frequencyHz = effectiveRate / period;
    result.confidence = std::clamp(1.0 - score, 0.0, 1.0);
    result.voiced = std::isfinite(result.frequencyHz) &&
                    result.frequencyHz >= minimumFrequencyHz_ &&
                    result.frequencyHz <= maximumFrequencyHz_;
    return result;
}

} // namespace hms::dsp
