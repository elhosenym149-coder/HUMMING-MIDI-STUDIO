#include "hms/experimental/wav_reader.hpp"
#include "hms/experimental/yin.hpp"

#include <algorithm>
#include <cstddef>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <fstream>
#include <filesystem>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <sstream>
#include <string>
#include <vector>

namespace {

struct Arguments {
    std::string input;
    double expected_hz{0.0};
    double tolerance_cents{10.0};
    bool expect_unvoiced{false};
    std::string trajectory_json;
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
        } else if (option == "--trajectory-json" && index + 1 < argc) {
            args.trajectory_json = argv[++index];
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

std::string json_escape(const std::string& value) {
    std::ostringstream escaped;
    for (const unsigned char character : value) {
        switch (character) {
            case '"': escaped << "\\\""; break;
            case '\\': escaped << "\\\\"; break;
            case '\b': escaped << "\\b"; break;
            case '\f': escaped << "\\f"; break;
            case '\n': escaped << "\\n"; break;
            case '\r': escaped << "\\r"; break;
            case '\t': escaped << "\\t"; break;
            default:
                if (character < 0x20) {
                    escaped << "\\u" << std::hex << std::setw(4)
                            << std::setfill('0') << static_cast<int>(character)
                            << std::dec;
                } else {
                    escaped << static_cast<char>(character);
                }
        }
    }
    return escaped.str();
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
        struct FrameRecord { std::size_t start_sample; hms::experimental::PitchEstimate estimate; };
        std::vector<FrameRecord> frame_records;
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
                frame_records.push_back({start, estimate});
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

        if (!args.trajectory_json.empty()) {
            std::ofstream trajectory(args.trajectory_json, std::ios::binary);
            if (!trajectory) {
                throw std::runtime_error("Unable to create trajectory JSON: " + args.trajectory_json);
            }
            trajectory << std::fixed << std::setprecision(9);
            trajectory << "{\n  \"schema\": \"hms.pitch_trajectory.experimental.v0\",\n"
                       << "  \"estimator\": {\"name\": \"HMS experimental YIN\", \"version\": \"0.1.0\", \"parameters\": {\"minimum_frequency_hz\": " << config.minimum_frequency_hz
                       << ", \"maximum_frequency_hz\": " << config.maximum_frequency_hz
                       << ", \"threshold\": " << config.threshold
                       << ", \"maximum_accepted_cmnd\": " << config.maximum_accepted_cmnd
                       << ", \"minimum_rms\": " << config.minimum_rms << "}},\n"
                       << "  \"fixture_id\": \"" << json_escape(std::filesystem::path(args.input).stem().string()) << "\",\n"
                       << "  \"frame_time_reference\": \"window_start\",\n"
                       << "  \"pitch_reference_time\": \"window_center\",\n"
                       << "  \"source\": {\"sample_rate_hz\": " << audio.sample_rate_hz
                       << ", \"sample_count\": " << audio.mono_samples.size() << "},\n"
                       << "  \"frame_size_samples\": " << frame_size
                       << ", \"hop_size_samples\": " << hop_size << ",\n"
                       << "  \"frames\": [\n";
            for (std::size_t index = 0; index < frame_records.size(); ++index) {
                const auto& record = frame_records[index];
                const auto time_ns = static_cast<std::uint64_t>(
                    static_cast<long double>(record.start_sample) * 1000000000.0L /
                    static_cast<long double>(audio.sample_rate_hz));
                const auto center_time_ns = static_cast<std::uint64_t>(
                    static_cast<long double>(record.start_sample + frame_size / 2) * 1000000000.0L /
                    static_cast<long double>(audio.sample_rate_hz));
                trajectory << "    {\"start_sample\": " << record.start_sample
                           << ", \"time_ns\": " << time_ns
                           << ", \"pitch_reference_time_ns\": " << center_time_ns
                           << ", \"voiced\": " << (record.estimate.voiced ? "true" : "false")
                           << ", \"f0_hz\": ";
                if (record.estimate.voiced) {
                    trajectory << record.estimate.frequency_hz;
                } else {
                    trajectory << "null";
                }
                trajectory << ", \"pitch_cents_a4\": ";
                if (record.estimate.voiced) {
                    trajectory << 1200.0 * std::log2(record.estimate.frequency_hz / 440.0);
                } else {
                    trajectory << "null";
                }
                trajectory << ", \"confidence\": " << record.estimate.confidence
                           << ", \"rms\": " << record.estimate.rms << "}";
                if (index + 1 < frame_records.size()) trajectory << ",";
                trajectory << "\n";
            }
            trajectory << "  ]\n}\n";
            if (!trajectory) {
                throw std::runtime_error("Failed while writing trajectory JSON");
            }
        }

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
