#include "hms/experimental/yin.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace hms::experimental {
namespace {

double parabolic_offset(double left, double center, double right) {
    const double denominator = left - 2.0 * center + right;
    if (std::abs(denominator) < 1.0e-12) {
        return 0.0;
    }
    const double offset = 0.5 * (left - right) / denominator;
    return std::clamp(offset, -1.0, 1.0);
}

}  // namespace

PitchEstimate estimate_yin(const std::vector<double>& frame,
                           const YinConfig& config) {
    if (!std::isfinite(config.sample_rate_hz) ||
        !std::isfinite(config.minimum_frequency_hz) ||
        !std::isfinite(config.maximum_frequency_hz) ||
        !std::isfinite(config.threshold) ||
        !std::isfinite(config.maximum_accepted_cmnd) ||
        !std::isfinite(config.minimum_rms) ||
        !(config.sample_rate_hz > 0.0) ||
        !(config.minimum_frequency_hz > 0.0) ||
        !(config.maximum_frequency_hz > config.minimum_frequency_hz) ||
        !(config.threshold > 0.0 && config.threshold < 1.0) ||
        !(config.maximum_accepted_cmnd > 0.0 && config.maximum_accepted_cmnd <= 1.0) ||
        !(config.minimum_rms >= 0.0)) {
        throw std::invalid_argument("Invalid YIN configuration");
    }

    PitchEstimate result{};
    if (frame.size() < 8) {
        return result;
    }

    double energy = 0.0;
    for (const double sample : frame) {
        if (!std::isfinite(sample)) {
            throw std::invalid_argument("Input frame contains a non-finite sample");
        }
        energy += sample * sample;
    }
    result.rms = std::sqrt(energy / static_cast<double>(frame.size()));
    if (result.rms < config.minimum_rms) {
        return result;
    }

    const double minimum_lag_value = std::max(
        2.0, std::floor(config.sample_rate_hz / config.maximum_frequency_hz));
    const double maximum_lag_value =
        std::ceil(config.sample_rate_hz / config.minimum_frequency_hz);

    // Reject unusable/out-of-frame lag ranges before converting floating-point
    // values to size_t; extreme but finite frequency settings must not overflow.
    if (!std::isfinite(minimum_lag_value) ||
        !std::isfinite(maximum_lag_value) ||
        maximum_lag_value >= static_cast<double>(frame.size() / 2) ||
        minimum_lag_value >= maximum_lag_value) {
        return result;
    }

    const auto minimum_lag = static_cast<std::size_t>(minimum_lag_value);
    const auto maximum_lag = static_cast<std::size_t>(maximum_lag_value);

    // Use a fixed comparison window for every lag to avoid lag-dependent
    // sample counts in the difference function.
    const std::size_t comparison_size = frame.size() - maximum_lag;
    std::vector<double> difference(maximum_lag + 1, 0.0);
    std::vector<double> cumulative_mean_normalized(maximum_lag + 1, 1.0);

    for (std::size_t lag = 1; lag <= maximum_lag; ++lag) {
        double sum = 0.0;
        for (std::size_t index = 0; index < comparison_size; ++index) {
            const double delta = frame[index] - frame[index + lag];
            sum += delta * delta;
        }
        difference[lag] = sum;
    }

    double running_sum = 0.0;
    for (std::size_t lag = 1; lag <= maximum_lag; ++lag) {
        running_sum += difference[lag];
        if (running_sum > std::numeric_limits<double>::epsilon()) {
            cumulative_mean_normalized[lag] =
                difference[lag] * static_cast<double>(lag) / running_sum;
        }
    }

    std::size_t selected_lag = 0;
    for (std::size_t lag = minimum_lag; lag <= maximum_lag; ++lag) {
        if (cumulative_mean_normalized[lag] < config.threshold) {
            selected_lag = lag;
            while (selected_lag < maximum_lag &&
                   cumulative_mean_normalized[selected_lag + 1] <
                       cumulative_mean_normalized[selected_lag]) {
                ++selected_lag;
            }
            break;
        }
    }

    if (selected_lag == 0) {
        selected_lag = minimum_lag;
        for (std::size_t lag = minimum_lag + 1; lag <= maximum_lag; ++lag) {
            if (cumulative_mean_normalized[lag] <
                cumulative_mean_normalized[selected_lag]) {
                selected_lag = lag;
            }
        }
    }

    const double selected_score = cumulative_mean_normalized[selected_lag];
    if (!std::isfinite(selected_score) ||
        selected_score > config.maximum_accepted_cmnd) {
        return result;
    }

    double offset = 0.0;
    if (selected_lag > 1 && selected_lag < maximum_lag) {
        offset = parabolic_offset(
            cumulative_mean_normalized[selected_lag - 1],
            cumulative_mean_normalized[selected_lag],
            cumulative_mean_normalized[selected_lag + 1]);
    }

    result.period_samples = static_cast<double>(selected_lag) + offset;
    result.frequency_hz = config.sample_rate_hz / result.period_samples;
    result.confidence = std::clamp(1.0 - selected_score, 0.0, 1.0);
    result.voiced = std::isfinite(result.frequency_hz) &&
                    result.frequency_hz >= config.minimum_frequency_hz &&
                    result.frequency_hz <= config.maximum_frequency_hz;
    if (!result.voiced) {
        result.frequency_hz = 0.0;
        result.confidence = 0.0;
    }
    return result;
}

}  // namespace hms::experimental
