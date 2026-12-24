#include "core/PerformanceQuantizer.h"

#include <cassert>
#include <cmath>
#include <limits>

using namespace hms::core;

int main() {
    PerformanceTake take;
    take.sampleRate = 48000.0;
    PerformanceEvent note{};
    note.kind = EventKind::Note;
    note.samplePosition = 1100;
    note.durationSamples = 5000;
    note.pitchCents = 6000.0;
    note.confidence = 0.95;
    assert(take.append(note));

    PerformanceEvent pitch{};
    pitch.kind = EventKind::Pitch;
    pitch.samplePosition = 2500;
    pitch.pitchCents = 6025.0;
    pitch.confidence = 0.9;
    assert(take.append(pitch));

    PerformanceEvent outside{};
    outside.kind = EventKind::Note;
    outside.samplePosition = 9000;
    outside.durationSamples = 5000;
    outside.pitchCents = 6200.0;
    outside.confidence = 0.95;
    assert(take.append(outside));

    PerformanceEvent grace{};
    grace.kind = EventKind::Note;
    grace.samplePosition = 6500;
    grace.durationSamples = 500;
    grace.pitchCents = 6400.0;
    grace.confidence = 0.95;
    assert(take.append(grace));

    PerformanceEvent boundary{};
    boundary.kind = EventKind::PhraseBoundary;
    boundary.samplePosition = 12000;
    boundary.confidence = 1.0;
    assert(take.append(boundary));

    PerformanceQuantizeOptions options;
    options.tempoBpm = 120.0; // 1/16 grid = 6000 samples at 48 kHz.
    options.gridDenominator = 16;
    options.strength = 0.5;
    options.toleranceGridFraction = 0.35;
    options.graceNoteMinimumGridFraction = 0.2;

    PerformanceTake output;
    PerformanceQuantizeSummary summary;
    assert(PerformanceQuantizer::apply(take, options, output, summary));
    assert(take.events[0].samplePosition == 1100); // Non-destructive.
    assert(output.events[0].samplePosition == 550); // Halfway toward grid zero.
    assert(output.events[1].samplePosition == 1950); // Expression follows its note.
    assert(summary.quantizedOnsets == 1);
    assert(summary.shiftedExpressionEvents == 1);
    assert(summary.preservedOutsideTolerance == 1);
    assert(summary.preservedGraceNotes == 1);
    assert(output.events.back().kind == EventKind::PhraseBoundary);
    assert(output.events.back().samplePosition == 12000);

    // Eighth-note triplet grid is supported (quarter-note / 3).
    options.gridDenominator = 12;
    options.strength = 1.0;
    PerformanceTake tripletOutput;
    PerformanceQuantizeSummary tripletSummary;
    assert(PerformanceQuantizer::apply(take, options, tripletOutput, tripletSummary));
    assert(tripletSummary.quantizedOnsets >= 1);
    assert(tripletOutput.events[0].samplePosition == 0);

    // Sixteenth-note triplet grid is also accepted.
    options.gridDenominator = 24;
    PerformanceTake sixteenthTripletOutput;
    PerformanceQuantizeSummary sixteenthTripletSummary;
    assert(PerformanceQuantizer::apply(take, options, sixteenthTripletOutput,
                                       sixteenthTripletSummary));
    assert(sixteenthTripletSummary.quantizedOnsets >= 1);
    assert(sixteenthTripletOutput.events[0].samplePosition == 0);

    // Swing delays odd sixteenth-grid slots; the quantizer must target the
    // swung subdivision rather than flattening the performance to straight time.
    PerformanceTake swingTake;
    swingTake.sampleRate = 48000.0;
    PerformanceEvent swungNote{};
    swungNote.kind = EventKind::Note;
    swungNote.samplePosition = 7100;
    swungNote.durationSamples = 5000;
    swungNote.pitchCents = 6000.0;
    swungNote.confidence = 0.95;
    assert(swingTake.append(swungNote));
    options.gridDenominator = 16;
    options.tempoBpm = 120.0;
    options.strength = 1.0;
    options.toleranceGridFraction = 0.5;
    options.swing = 0.2;
    PerformanceTake swingOutput;
    PerformanceQuantizeSummary swingSummary;
    assert(PerformanceQuantizer::apply(swingTake, options, swingOutput, swingSummary));
    assert(swingOutput.events[0].samplePosition == 7200);
    assert(swingSummary.quantizedOnsets == 1);

    // A note can be shifted safely while an expression event inside it
    // would overflow when it follows the same positive timing correction.
    // Reject the whole refinement and leave both output and summary untouched.
    PerformanceTake overflowTake;
    overflowTake.sampleRate = 384000.0;
    const auto maxSample = std::numeric_limits<std::int64_t>::max();
    PerformanceEvent edgeNote{};
    edgeNote.kind = EventKind::Note;
    edgeNote.samplePosition = maxSample - 1200000;
    edgeNote.durationSamples = 1150000.0;
    edgeNote.pitchCents = 6000.0;
    edgeNote.confidence = 0.99;
    assert(overflowTake.append(edgeNote));
    PerformanceEvent edgePitch{};
    edgePitch.kind = EventKind::Pitch;
    edgePitch.samplePosition = maxSample - 100000;
    edgePitch.pitchCents = 6025.0;
    edgePitch.confidence = 0.99;
    assert(overflowTake.append(edgePitch));

    options.tempoBpm = 20.0;
    options.gridDenominator = 4;
    options.strength = 1.0;
    options.toleranceGridFraction = 0.5;
    options.swing = 0.0;
    PerformanceTake overflowOutput = overflowTake;
    PerformanceQuantizeSummary overflowSummary{};
    overflowSummary.quantizedOnsets = 77;
    assert(!PerformanceQuantizer::apply(overflowTake, options,
                                        overflowOutput, overflowSummary));
    assert(overflowOutput.events[0].samplePosition ==
           overflowTake.events[0].samplePosition);
    assert(overflowOutput.events[1].samplePosition ==
           overflowTake.events[1].samplePosition);
    assert(overflowSummary.quantizedOnsets == 77);

    // Huge subdivision indices cannot be represented exactly as doubles.
    // The quantizer must fail closed rather than risk an invalid integer cast.
    PerformanceTake hugeTake;
    hugeTake.sampleRate = 8000.0;
    PerformanceEvent hugeNote{};
    hugeNote.kind = EventKind::Note;
    hugeNote.samplePosition = maxSample;
    hugeNote.durationSamples = 1000.0;
    hugeNote.pitchCents = 6000.0;
    hugeNote.confidence = 0.99;
    assert(hugeTake.append(hugeNote));
    options.tempoBpm = 300.0;
    options.gridDenominator = 32;
    PerformanceTake hugeOutput;
    PerformanceQuantizeSummary hugeSummary;
    assert(!PerformanceQuantizer::apply(hugeTake, options,
                                        hugeOutput, hugeSummary));

    options.swing = 0.0;
    options.tempoBpm = 0.0;
    PerformanceTake unchanged = output;
    assert(!PerformanceQuantizer::apply(take, options, output, summary));
    assert(output.events[0].samplePosition == unchanged.events[0].samplePosition);
    return 0;
}
