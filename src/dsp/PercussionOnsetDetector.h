#pragma once

#include <cstddef>

namespace hms::dsp {

struct PercussionHit {
    int midiNote{38};
    int velocity{80};
    double confidence{0.0};
};

// Allocation-free, mono transient detector for beatboxing/percussive input.
// It classifies broad low/mid/high spectral energy, not individual drum timbres.
class PercussionOnsetDetector {
public:
    void setSampleRate(double sampleRateHz) noexcept;
    void reset() noexcept;
    bool pushSample(double sample, PercussionHit& hit) noexcept;

private:
    double sampleRateHz_{44100.0};
    double lowAlpha_{0.0211};
    double midAlpha_{0.2485};
    double lowPass150_{0.0};
    double lowPass2k_{0.0};
    double fastEnergy_{0.0};
    double slowEnergy_{0.0};
    double lowEnergy_{0.0};
    double midEnergy_{0.0};
    double highEnergy_{0.0};
    std::size_t cooldownSamples_{0};
    std::size_t pendingSamples_{0};
    bool onsetPending_{false};
    bool armed_{true};
};

} // namespace hms::dsp
