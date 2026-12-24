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
// Keep the exclusive upper bound exact: double(INT64_MAX) rounds to 2^63.
constexpr double kInt64UpperExclusive = 9223372036854775808.0;
constexpr double kLargestExactInteger = 9007199254740991.0;

bool nearestGrid(double position, double grid, double swing, double& best) {
    const double base = std::floor(position / grid);
    // Beyond 2^53, a double cannot represent every subdivision index exactly.
    // Reject rather than silently choosing the wrong swing parity or grid slot.
    if (!std::isfinite(base) || base < 0.0 || base > kLargestExactInteger)
        return false;

    double distance = std::numeric_limits<double>::max();
    bool found = false;
    for (int offset = -1; offset <= 2; ++offset) {
        const double index = base + static_cast<double>(offset);
        if (index < 0.0) continue;
        double target = index * grid;
        if (std::fmod(index, 2.0) >= 1.0) target += swing * grid;
        if (!std::isfinite(target) || target < 0.0 ||
            target >= kInt64UpperExclusive)
            continue;
        const double candidateDistance = std::abs(position - target);
        if (candidateDistance < distance) {
            distance = candidateDistance;
            best = target;
            found = true;
        }
    }
    return found;
}

bool roundedInt64(double value, std::int64_t& result) {
    if (!std::isfinite(value) || value < -kInt64UpperExclusive ||
        value >= kInt64UpperExclusive)
        return false;
    const double rounded = std::round(value);
    if (rounded < -kInt64UpperExclusive || rounded >= kInt64UpperExclusive)
        return false;
    result = static_cast<std::int64_t>(rounded);
    return true;
}

bool addShift(std::int64_t position, std::int64_t delta,
              std::int64_t& shifted) {
    const auto maximum = std::numeric_limits<std::int64_t>::max();
    if (delta > 0 && position > maximum - delta) return false;
    if (delta < 0) {
        const auto magnitude = static_cast<std::uint64_t>(-(delta + 1)) + 1U;
        if (magnitude > static_cast<std::uint64_t>(position)) return false;
    }
    shifted = position + delta;
    return shifted >= 0;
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
        double target = 0.0;
        if (!nearestGrid(static_cast<double>(event.samplePosition), grid,
                         options.swing, target))
            return false;
        const double rawDelta = target - static_cast<double>(event.samplePosition);
        if (std::abs(rawDelta) > grid * options.toleranceGridFraction) {
            ++local.preservedOutsideTolerance;
            continue;
        }
        const double adjusted = rawDelta * options.strength;
        if (std::abs(adjusted) < 0.5) continue;
        std::int64_t delta = 0;
        if (!roundedInt64(adjusted, delta)) return false;
        std::int64_t duration = 0;
        if (!roundedInt64(event.durationSamples, duration)) continue;
        std::int64_t shiftedStart = 0;
        if (event.samplePosition > std::numeric_limits<std::int64_t>::max() - duration ||
            !addShift(event.samplePosition, delta, shiftedStart))
            continue;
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
            std::int64_t shiftedPosition = 0;
            if (!addShift(event.samplePosition, shift->delta, shiftedPosition))
                return false;
            event.samplePosition = shiftedPosition;
            ++local.shiftedExpressionEvents;
        } else if (event.kind == EventKind::Note ||
                   event.kind == EventKind::PercussionHit) {
            const auto own = std::find_if(shifts.begin(), shifts.end(),
                [&](const NoteShift& note) { return note.start == event.samplePosition; });
            if (own != shifts.end()) {
                std::int64_t shiftedPosition = 0;
                if (!addShift(event.samplePosition, own->delta, shiftedPosition))
                    return false;
                event.samplePosition = shiftedPosition;
            }
        }
    }
    if (!refined.normalize()) return false;
    output = std::move(refined);
    summary = local;
    return true;
}

} // namespace hms::core
