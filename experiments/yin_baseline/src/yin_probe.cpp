#include "hms/experimental/wav_reader.hpp"
#include "hms/experimental/yin.hpp"

#include <algorithm>
#include <cstddef>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct Arguments {
    std::string input;
    double expected_hz{0.0};
    double tolerance_cents{10.0};
    bool expect_unvoiced{false};
};

Arguments parse_arguments(int argc, char** argv) {
    Arguments args;
    for (int index = 1; index < argc; ++index) {
        const std::string option = argv[index];
        if (option == "--input" && index + 1 < argc) {
            args.input = argv[++index];
        } else if (option == "--expected-hz" && index + 1 < argc) {
            args.expected_hz = std::stod(argv[++index]);
        } else if (option == "--tolerance-cents" && index + 1 < argc) {
            args.tolerance_cents = std::stod(argv[++index]);
        } else if (option == "--expect-unvoiced") {
            args.expect_unvoiced = true;
        } else {
            throw std::invalid_argument("Unknown or incomplete argument: " + option);
        }
    }
    if (args.input.empty()) {
        throw std::invalid_argument("Required argument: --input <file.wav>");
    }
    if (args.expected_hz < 0.0 || args.tolerance_cents < 0.0) {
        throw std::invalid_argument("Expected frequency and tolerance must be non-negative");
    }
    return args;
}

double median(std::vector<double> values) {
    if (values.empty()) {
        return 0.0;
    }
    const auto middle = values.begin() + static_cast<std::ptrdiff_t>(values.size() / 2);
    std::nth_element(values.begin(), middle, values.end());
    const double upper = *middle;
    if (values.size() % 2 != 0) {
        return upper;
    }
    const auto lower = std::max_element(values.begin(), middle);
    return (*lower + upper) * 0.5;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const Arguments args = parse_arguments(argc, argv);
        const auto audio = hms::experimental::read_pcm16_mono_wav(args.input);

        constexpr std::size_t frame_size = 2048;
        constexpr std::size_t hop_size = 512;
        std::vector<double> estimates;
        std::size_t total_frames = 0;

        hms::experimental::YinConfig config;
        config.sample_rate_hz = static_cast<double>(audio.sample_rate_hz);

        if (audio.mono_samples.size() >= frame_size) {
            for (std::size_t start = 0;
                 start + frame_size <= audio.mono_samples.size();
                 start += hop_size) {
                std::vector<double> frame(
                    audio.mono_samples.begin() + static_cast<std::ptrdiff_t>(start),
                    audio.mono_samples.begin() +
                        static_cast<std::ptrdiff_t>(start + frame_size));
                const auto estimate = hms::experimental::estimate_yin(frame, config);
                ++total_frames;
                if (estimate.voiced) {
                    estimates.push_back(estimate.frequency_hz);
                }
            }
        }

        const double median_hz = median(estimates);
        const double voiced_ratio = total_frames == 0
            ? 0.0
            : static_cast<double>(estimates.size()) / static_cast<double>(total_frames);
        const double error_cents = args.expected_hz > 0.0 && median_hz > 0.0
            ? 1200.0 * std::log2(median_hz / args.expected_hz)
            : 0.0;

        std::cout << std::fixed << std::setprecision(6)
                  << "{\"sample_rate_hz\":" << audio.sample_rate_hz
                  << ",\"sample_count\":" << audio.mono_samples.size()
                  << ",\"total_frames\":" << total_frames
                  << ",\"voiced_frames\":" << estimates.size()
                  << ",\"voiced_ratio\":" << voiced_ratio
                  << ",\"median_f0_hz\":" << median_hz
                  << ",\"expected_f0_hz\":" << args.expected_hz
                  << ",\"error_cents\":" << error_cents
                  << "}\n";

        if (args.expect_unvoiced) {
            return estimates.empty() ? 0 : 2;
        }
        if (args.expected_hz > 0.0) {
            return median_hz > 0.0 &&
                   std::abs(error_cents) <= args.tolerance_cents ? 0 : 3;
        }
        return estimates.empty() ? 4 : 0;
    } catch (const std::exception& error) {
        std::cerr << "hms_yin_probe: " << error.what() << '\n';
        return 1;
    }
}
