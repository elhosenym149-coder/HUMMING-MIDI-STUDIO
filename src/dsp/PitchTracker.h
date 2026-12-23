#pragma once

#include <array>
#include <cstddef>

namespace hms::dsp {

struct PitchEstimate {
    bool voiced{false};
    double frequencyHz{0.0};
    double confidence{0.0};
    double rms{0.0};
};

class PitchTracker {
public:
    void setSampleRate(double sampleRateHz) noexcept;
    void setFrequencyRange(double minimumHz, double maximumHz) noexcept;
    void reset() noexcept;
    bool pushSample(double sample, double minimumRms, PitchEstimate& estimate) noexcept;
    std::size_t latencySamples() const noexcept;

private:
    static constexpr std::size_t kAnalysisFrameSize = 2048;
    static constexpr std::size_t kMaximumDecimation = 4;
    static constexpr std::size_t kRingSize = kAnalysisFrameSize * kMaximumDecimation;
    static constexpr std::size_t kHopSize = 512;
    static constexpr double kYinThreshold = 0.15;
    static constexpr double kMaximumAcceptedCmnd = 0.35;

    PitchEstimate estimate(double minimumRms) noexcept;
    std::size_t decimation() const noexcept;

    std::array<double, kRingSize> ring_{};
    std::array<double, kAnalysisFrameSize> orderedFrame_{};
    std::array<double, kAnalysisFrameSize / 2 + 1> difference_{};
    std::array<double, kAnalysisFrameSize / 2 + 1> normalized_{};
    std::size_t writeIndex_{0};
    std::size_t samplesSinceAnalysis_{0};
    std::size_t samplesCollected_{0};
    double sampleRateHz_{44100.0};
    double minimumFrequencyHz_{80.0};
    double maximumFrequencyHz_{800.0};
};

} // namespace hms::dsp
