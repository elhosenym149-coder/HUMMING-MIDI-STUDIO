#pragma once

#include "core/PerformanceEventModel.h"

#include <cstdint>

namespace hms::core {

struct ExpressionAnalysisConfig {
    double minimumConfidence{0.55};
    double vibratoMinimumDepthCents{7.0};
    double vibratoMaximumDepthCents{85.0};
    double vibratoMinimumRateHz{3.0};
    double vibratoMaximumRateHz{12.0};
    double glideMinimumRateCentsPerSecond{45.0};
    double trillMinimumRateHz{5.0};
    std::int64_t minimumSpanSamples{2048};
};

struct ExpressionAnalysisSummary {
    std::uint32_t pitchPoints{0};
    std::uint32_t vibratoSpans{0};
    std::uint32_t glideSpans{0};
    std::uint32_t trillSpans{0};
};

// Offline/worker-thread analysis. Appends articulation spans to a separate
// take; it never mutates or destroys the original pitch contour.
class ExpressionExtractor {
public:
    static ExpressionAnalysisSummary analyze(const PerformanceTake& source,
                                             PerformanceTake& expressionTake,
                                             const ExpressionAnalysisConfig& config = {});
};

} // namespace hms::core
