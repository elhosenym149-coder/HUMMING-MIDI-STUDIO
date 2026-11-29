#include "hms/experimental/yin.hpp"

#include <cmath>
#include <iostream>
#include <initializer_list>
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

    const double quarter_tone_a4 = 440.0 * std::pow(2.0, 50.0 / 1200.0);
    passed = expect_pitch("A4 plus 50 cents", sine(quarter_tone_a4),
                          quarter_tone_a4, 2.0) && passed;
    const double microtonal_pitch = 220.0 * std::pow(2.0, 150.0 / 1200.0);
    passed = expect_pitch("A3 plus 150 cents", sine(microtonal_pitch),
                          microtonal_pitch, 2.0) && passed;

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

    // Reject non-finite configuration values before any lag conversion.
    for (const double invalid_value : {
             std::numeric_limits<double>::quiet_NaN(),
             std::numeric_limits<double>::infinity()}) {
        hms::experimental::YinConfig invalid_config;
        invalid_config.sample_rate_hz = invalid_value;
        bool rejected = false;
        try {
            (void)hms::experimental::estimate_yin(sine(220.0), invalid_config);
        } catch (const std::invalid_argument&) {
            rejected = true;
        }
        if (!rejected) {
            std::cerr << "YIN config: non-finite sample rate must be rejected\n";
            passed = false;
        }
    }

    // A finite but implausibly small minimum frequency must not overflow
    // when the maximum lag is converted to an integer sample count.
    hms::experimental::YinConfig extreme_frequency_config;
    extreme_frequency_config.minimum_frequency_hz = 1.0e-300;
    const auto extreme_frequency_estimate =
        hms::experimental::estimate_yin(sine(220.0), extreme_frequency_config);
    if (extreme_frequency_estimate.voiced) {
        std::cerr << "YIN config: out-of-frame lag range must remain unvoiced\n";
        passed = false;
    }

    if (passed) {
        std::cout << "YIN synthetic baseline tests passed\n";
        return 0;
    }
    return 1;
}
