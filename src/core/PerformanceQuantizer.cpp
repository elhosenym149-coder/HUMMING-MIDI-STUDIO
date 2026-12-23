#include "core/PerformanceQuantizer.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>
#include <utility>

namespace hms::core {
namespace {
struct NoteShift {
    std::int64_t start{0};
    std::int64_t end{0};
    std::int64_t delta{0};
};
bool validOptions(const PerformanceTake& take,
                  const PerformanceQuantizeOptions& options) {
    return take.isValid() && std::isfinite(options.tempoBpm) &&
        options.tempoBpm >= 20.0 && options.tempoBpm <= 300.0 &&
        (options.gridDenominator == 4 || options.gridDenominator == 8 ||
         options.gridDenominator == 12 || options.gridDenominator == 16 ||
         options.gridDenominator == 24 || options.gridDenominator == 32) &&
        std::isfinite(options.strength) && options.strength >= 0.0 &&
        options.strength <= 1.0 &&
        std::isfinite(options.toleranceGridFraction) &&
        options.toleranceGridFraction >= 0.0 &&
        options.toleranceGridFraction <= 0.5 &&
        std::isfinite(options.swing) && options.swing >= 0.0 &&
        options.swing <= 0.33 &&
        std::isfinite(options.minimumConfidence) &&
        options.minimumConfidence >= 0.0 && options.minimumConfidence <= 1.0 &&
        std::isfinite(options.graceNoteMinimumGridFraction) &&
        options.graceNoteMinimumGridFraction >= 0.0 &&
        options.graceNoteMinimumGridFraction <= 1.0;
}
double nearestGrid(double position, double grid, double swing) {
    const auto base = static_cast<std::int64_t>(std::floor(position / grid));
    double best = 0.0;
    double distance = std::numeric_limits<double>::max();
    for (std::int64_t index = std::max<std::int64_t>(0, base - 1);
         index <= base + 2; ++index) {
        const double target = static_cast<double>(index) * grid +
            ((index & 1) ? swing * grid : 0.0);
        const double candidateDistance = std::abs(position - target);
        if (candidateDistance < distance) {
            distance = candidateDistance;
            best = target;
        }
    }
    return best;
}
}

bool PerformanceQuantizer::apply(
    const PerformanceTake& input,
    const PerformanceQuantizeOptions& options,
    PerformanceTake& output,
    PerformanceQuantizeSummary& summary) {
    if (!validOptions(input, options)) return false;
    const double quarterSamples = input.sampleRate * 60.0 / options.tempoBpm;
    const double grid = quarterSamples * 4.0 / options.gridDenominator;
    if (!std::isfinite(grid) || grid < 1.0) return false;

    PerformanceTake refined = input;
    PerformanceQuantizeSummary local{};
    std::vector<NoteShift> shifts;
    shifts.reserve(input.events.size());

    for (const auto& event : input.events) {
        if ((event.kind != EventKind::Note && event.kind != EventKind::PercussionHit) ||
            event.confidence < options.minimumConfidence)
            continue;
        if (event.durationSamples < grid * options.graceNoteMinimumGridFraction) {
            ++local.preservedGraceNotes;
            continue;
        }
        const double target = nearestGrid(static_cast<double>(event.samplePosition),
                                          grid, options.swing);
        const double rawDelta = target - static_cast<double>(event.samplePosition);
        if (std::abs(rawDelta) > grid * options.toleranceGridFraction) {
            ++local.preservedOutsideTolerance;
            continue;
        }
        const double adjusted = rawDelta * options.strength;
        if (std::abs(adjusted) < 0.5) continue;
        const auto delta = static_cast<std::int64_t>(std::llround(adjusted));
        if (event.durationSamples > static_cast<double>(std::numeric_limits<std::int64_t>::max()))
            continue;
        const auto duration = static_cast<std::int64_t>(std::llround(event.durationSamples));
        if (event.samplePosition > std::numeric_limits<std::int64_t>::max() - duration)
            continue;
        if (delta > 0 && event.samplePosition > std::numeric_limits<std::int64_t>::max() - delta)
            continue;
        if (event.samplePosition + delta < 0) continue;
        const auto end = event.samplePosition + duration;
        shifts.push_back({event.samplePosition, end, delta});
        local.maximumShiftSamples = std::max(local.maximumShiftSamples,
                                              std::abs(static_cast<double>(delta)));
        ++local.quantizedOnsets;
    }

    if (shifts.empty()) {
        output = input;
        summary = local;
        return true;
    }

    for (auto& event : refined.events) {
        const auto shift = std::find_if(shifts.begin(), shifts.end(),
            [&](const NoteShift& note) {
                return event.samplePosition >= note.start &&
                       event.samplePosition < note.end;
            });
        if (shift != shifts.end() &&
            event.kind != EventKind::Note && event.kind != EventKind::PercussionHit) {
            event.samplePosition += shift->delta;
            ++local.shiftedExpressionEvents;
        } else if (event.kind == EventKind::Note ||
                   event.kind == EventKind::PercussionHit) {
            const auto own = std::find_if(shifts.begin(), shifts.end(),
                [&](const NoteShift& note) { return note.start == event.samplePosition; });
            if (own != shifts.end()) event.samplePosition += own->delta;
        }
    }
    if (!refined.normalize()) return false;
    output = std::move(refined);
    summary = local;
    return true;
}

} // namespace hms::core
