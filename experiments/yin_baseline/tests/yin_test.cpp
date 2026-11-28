#include "hms/experimental/yin.hpp"

#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <random>
#include <vector>

namespace {

constexpr double kSampleRate = 44100.0;
constexpr std::size_t kFrameSize = 2048;

std::vector<double> sine(double frequency_hz) {
    std::vector<double> frame(kFrameSize);
    for (std::size_t index = 0; index < frame.size(); ++index) {
        const double time = static_cast<double>(index) / kSampleRate;
        frame[index] = 0.65 * std::sin(2.0 * 3.14159265358979323846 *
                                      frequency_hz * time);
    }
    return frame;
}

double cents_error(double measured_hz, double expected_hz) {
    return 1200.0 * std::log2(measured_hz / expected_hz);
}

bool expect_pitch(const char* label, const std::vector<double>& frame,
                  double expected_hz, double tolerance_cents) {
    const auto estimate = hms::experimental::estimate_yin(frame);
    if (!estimate.voiced) {
        std::cerr << label << ": expected voiced estimate\n";
        return false;
    }
    const double error = std::abs(cents_error(estimate.frequency_hz, expected_hz));
    if (error > tolerance_cents) {
        std::cerr << label << ": pitch error " << error << " cents\n";
        return false;
    }
    if (!(estimate.confidence > 0.0 && estimate.confidence <= 1.0)) {
        std::cerr << label << ": invalid confidence\n";
        return false;
    }
    return true;
}

}  // namespace

int main() {
    bool passed = true;

    passed = expect_pitch("220 Hz sine", sine(220.0), 220.0, 5.0) && passed;
    passed = expect_pitch("440 Hz sine", sine(440.0), 440.0, 5.0) && passed;

    auto harmonic = sine(220.0);
    for (std::size_t index = 0; index < harmonic.size(); ++index) {
        const double time = static_cast<double>(index) / kSampleRate;
        harmonic[index] =
            0.70 * std::sin(2.0 * 3.14159265358979323846 * 220.0 * time) +
            0.22 * std::sin(2.0 * 3.14159265358979323846 * 440.0 * time) +
            0.08 * std::sin(2.0 * 3.14159265358979323846 * 660.0 * time);
    }
    passed = expect_pitch("220 Hz harmonic-rich", harmonic, 220.0, 8.0) && passed;

    std::vector<double> silence(kFrameSize, 0.0);
    const auto silence_estimate = hms::experimental::estimate_yin(silence);
    if (silence_estimate.voiced) {
        std::cerr << "silence: must not be voiced\n";
        passed = false;
    }

    std::mt19937 generator(20261128);
    std::uniform_real_distribution<double> distribution(-0.02, 0.02);
    std::vector<double> noise(kFrameSize);
    for (double& sample : noise) {
        sample = distribution(generator);
    }
    const auto noise_estimate = hms::experimental::estimate_yin(noise);
    if (noise_estimate.voiced) {
        std::cerr << "noise: must not be voiced\n";
        passed = false;
    }

    if (passed) {
        std::cout << "YIN synthetic baseline tests passed\n";
        return 0;
    }
    return 1;
}
