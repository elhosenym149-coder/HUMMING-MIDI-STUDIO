#include "dsp/PitchTracker.h"

#include <cmath>
#include <iostream>
#include <vector>

namespace {
constexpr double kPi = 3.14159265358979323846;

bool checkTone(double sampleRate, double frequency) {
    hms::dsp::PitchTracker tracker;
    tracker.setSampleRate(sampleRate);
    hms::dsp::PitchEstimate estimate{};
    int voicedFrames = 0;
    const int sampleCount = static_cast<int>(sampleRate * 0.20);

    for (int i = 0; i < sampleCount; ++i) {
        const double phase = 2.0 * kPi * frequency * static_cast<double>(i) / sampleRate;
        const double sample = 0.25 * std::sin(phase);
        if (tracker.pushSample(sample, 0.002, estimate) && estimate.voiced) {
            ++voicedFrames;
        }
    }

    if (voicedFrames == 0 || !estimate.voiced) {
        std::cerr << "No stable pitch for " << frequency << " Hz at "
                  << sampleRate << " Hz sample rate\n";
        return false;
    }

    const double centsError = std::abs(1200.0 * std::log2(estimate.frequencyHz / frequency));
    if (centsError > 25.0) {
        std::cerr << "Pitch error " << centsError << " cents for " << frequency
                  << " Hz at " << sampleRate << " Hz sample rate; detected "
                  << estimate.frequencyHz << " Hz\n";
        return false;
    }
    return true;
}

bool checkToneWithRange(double sampleRate, double frequency, double minimumHz, double maximumHz) {
    hms::dsp::PitchTracker tracker;
    tracker.setSampleRate(sampleRate);
    tracker.setFrequencyRange(minimumHz, maximumHz);
    hms::dsp::PitchEstimate estimate{};
    const int sampleCount = static_cast<int>(sampleRate * 0.20);
    int voicedFrames = 0;
    for (int i = 0; i < sampleCount; ++i) {
        const double phase = 2.0 * kPi * frequency * static_cast<double>(i) / sampleRate;
        if (tracker.pushSample(0.25 * std::sin(phase), 0.002, estimate) && estimate.voiced)
            ++voicedFrames;
    }
    if (voicedFrames == 0 || !estimate.voiced) {
        std::cerr << "Configured pitch range failed for " << frequency << " Hz\\n";
        return false;
    }
    const double cents = std::abs(1200.0 * std::log2(estimate.frequencyHz / frequency));
    return cents <= 25.0;
}
bool checkGate(double sampleRate) {
    hms::dsp::PitchTracker tracker;
    tracker.setSampleRate(sampleRate);
    hms::dsp::PitchEstimate estimate{};
    const int sampleCount = static_cast<int>(sampleRate * 0.15);
    for (int i = 0; i < sampleCount; ++i) {
        const double phase = 2.0 * kPi * 220.0 * static_cast<double>(i) / sampleRate;
        tracker.pushSample(0.0001 * std::sin(phase), 0.008, estimate);
    }
    return !estimate.voiced;
}
} // namespace

int main() {
    const std::vector<double> sampleRates{22050.0, 44100.0, 48000.0, 88200.0, 96000.0, 192000.0};
    const std::vector<double> tones{82.41, 110.0, 220.0, 329.63, 440.0, 659.25, 790.0};

    for (double sampleRate : sampleRates) {
        for (double frequency : tones) {
            if (!checkTone(sampleRate, frequency)) return 1;
        }
        if (!checkToneWithRange(sampleRate, 55.0, 50.0, 1500.0) ||
            !checkToneWithRange(sampleRate, 1100.0, 50.0, 1500.0)) return 1;
        if (!checkGate(sampleRate)) {
            std::cerr << "Noise gate failed at " << sampleRate << " Hz sample rate\n";
            return 1;
        }
    }

    std::cout << "Live pitch tracker synthetic tests passed\n";
    return 0;
}
