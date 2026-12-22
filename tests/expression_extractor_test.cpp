#include "core/ExpressionExtractor.h"

#include <cassert>
#include <cmath>

int main() {
    hms::core::PerformanceTake pitch;
    pitch.sampleRate = 48000.0;
    // Smooth rising glide with a small oscillatory contour.
    for (int i = 0; i < 64; ++i) {
        hms::core::PerformanceEvent e{};
        e.kind = hms::core::EventKind::Pitch;
        e.samplePosition = i * 512;
        e.pitchCents = 6900.0 + i * 2.0 + 16.0 * std::sin(i * 0.9);
        e.rawPitchCents = e.pitchCents;
        e.confidence = 0.95;
        assert(pitch.append(e));
    }
    hms::core::PerformanceTake expression;
    const auto summary = hms::core::ExpressionExtractor::analyze(pitch, expression);
    assert(summary.pitchPoints == 64);
    assert(summary.glideSpans > 0);
    assert(!expression.events.empty());
    for (const auto& e : expression.events) {
        assert(e.kind == hms::core::EventKind::Articulation);
        assert(e.isValid());
        assert(e.durationSamples > 0.0);
    }

    hms::core::PerformanceTake tooShort;
    tooShort.sampleRate = 48000.0;
    for (int i = 0; i < 2; ++i) {
        hms::core::PerformanceEvent e{};
        e.kind = hms::core::EventKind::Pitch;
        e.samplePosition = i * 100;
        e.pitchCents = 6900.0;
        e.confidence = 0.9;
        tooShort.append(e);
    }
    hms::core::PerformanceTake empty;
    const auto shortSummary = hms::core::ExpressionExtractor::analyze(tooShort, empty);
    assert(shortSummary.pitchPoints == 2);
    assert(empty.events.empty());
    return 0;
}
