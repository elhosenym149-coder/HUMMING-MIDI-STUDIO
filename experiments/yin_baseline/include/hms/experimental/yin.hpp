#pragma once

#include <cstddef>
#include <vector>

namespace hms::experimental {

struct YinConfig {
    double sample_rate_hz{44100.0};
    double minimum_frequency_hz{80.0};
    double maximum_frequency_hz{800.0};
    double threshold{0.15};
    double maximum_accepted_cmnd{0.35};
    double minimum_rms{0.01};
};

struct PitchEstimate {
    bool voiced{false};
    double frequency_hz{0.0};
    double confidence{0.0};
    double rms{0.0};
    double period_samples{0.0};
};

PitchEstimate estimate_yin(const std::vector<double>& frame,
                           const YinConfig& config = {});

}  // namespace hms::experimental
