#pragma once

#include "core/PerformanceEventModel.h"

#include <cstdint>

namespace hms::core {

struct PerformanceQuantizeOptions {
    double tempoBpm{120.0};
    std::uint16_t gridDenominator{16}; // 4=quarter, 8=eighth, 12=eighth-triplet, 16=sixteenth, 24=sixteenth-triplet, 32=32nd.
    double strength{0.35};             // 0=raw timing, 1=full grid.
    double toleranceGridFraction{0.35}; // Ignore onsets farther than this from a grid line.
    double swing{0.0};                 // Delays odd grid slots by 0..0.33 of one grid.
    double minimumConfidence{0.55};
    double graceNoteMinimumGridFraction{0.45};
};

struct PerformanceQuantizeSummary {
    std::uint32_t quantizedOnsets{0};
    std::uint32_t preservedOutsideTolerance{0};
    std::uint32_t preservedGraceNotes{0};
    std::uint32_t shiftedExpressionEvents{0};
    double maximumShiftSamples{0.0};
};

// Non-destructive worker-side timing refinement. Original input remains untouched.
class PerformanceQuantizer {
public:
    static bool apply(const PerformanceTake& input,
                      const PerformanceQuantizeOptions& options,
                      PerformanceTake& output,
                      PerformanceQuantizeSummary& summary);
};

} // namespace hms::core
