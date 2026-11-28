#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace hms::experimental {

struct WavAudio {
    std::uint32_t sample_rate_hz{0};
    std::vector<double> mono_samples;
};

WavAudio read_pcm16_mono_wav(const std::string& path);

}  // namespace hms::experimental
