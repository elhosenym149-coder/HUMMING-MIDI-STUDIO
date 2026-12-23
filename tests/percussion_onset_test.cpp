#include "dsp/PercussionOnsetDetector.h"

#include <algorithm>
#include <cmath>
#include <iostream>

namespace {
constexpr double kPi = 3.14159265358979323846;

bool feedBurst(hms::dsp::PercussionOnsetDetector& detector, double sampleRate,
               double frequency, int expectedNote) {
    hms::dsp::PercussionHit hit{};
    int detected = 0;
    const int burstSamples = static_cast<int>(sampleRate * 0.06);
    const int silenceSamples = static_cast<int>(sampleRate * 0.20);
    for (int i = 0; i < burstSamples + silenceSamples; ++i) {
        double sample = 0.0;
        if (i < burstSamples) {
            const double envelope = std::min(1.0, static_cast<double>(i) / 80.0);
            sample = 0.55 * envelope * std::sin(2.0 * kPi * frequency * i / sampleRate);
        }
        if (detector.pushSample(sample, hit)) {
            ++detected;
            if (hit.midiNote != expectedNote || hit.velocity < 1 || hit.velocity > 127) {
                std::cerr << "Wrong percussion classification for " << frequency
                          << " Hz: got MIDI " << hit.midiNote << "\n";
                return false;
            }
        }
    }
    if (detected != 1) {
        std::cerr << "Expected one onset for " << frequency << " Hz, got "
                  << detected << "\n";
        return false;
    }
    return true;
}
}

int main() {
    constexpr double sampleRate = 44100.0;
    hms::dsp::PercussionOnsetDetector detector;
    detector.setSampleRate(sampleRate);
    if (!feedBurst(detector, sampleRate, 80.0, 36)) return 1;
    if (!feedBurst(detector, sampleRate, 1000.0, 38)) return 1;
    if (!feedBurst(detector, sampleRate, 8000.0, 42)) return 1;

    detector.reset();
    hms::dsp::PercussionHit hit{};
    for (int i = 0; i < static_cast<int>(sampleRate * 0.25); ++i) {
        if (detector.pushSample(0.0001 * std::sin(2.0 * kPi * 1000.0 * i / sampleRate), hit)) {
            std::cerr << "Noise triggered a percussion hit\n";
            return 1;
        }
    }
    std::cout << "Percussion onset detector tests passed\n";
    return 0;
}
