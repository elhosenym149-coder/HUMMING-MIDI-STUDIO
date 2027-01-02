#include "core/MaqamMidiTransformer.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <vector>

using namespace hms::core;

int main() {
    const std::vector<ArrangementSourceNote> source{
        {0, 1000, 60, 100, 2, 0.98},
        {1000, 900, 61, 90, 3, 0.95},
        {2000, 800, 64, 96, 4, 0.97},
        {3000, 700, 66, 88, 5, 0.92},
    };
    MaqamMidiTransformOptions options;
    options.tonicMidi = 60;
    options.scaleDegreesCents = {0, 200, 400, 500, 700, 900, 1100};
    options.lowestMidiNote = 48;
    options.highestMidiNote = 84;

    std::vector<ArrangementSourceNote> transformed;
    MaqamMidiTransformSummary summary;
    assert(MaqamMidiTransformer::transform(
        source, {}, options, transformed, summary));
    assert(transformed.size() == source.size());
    assert(summary.sourceNotes == source.size());
    assert(summary.transformedNotes == source.size());
    assert(summary.changedPitches > 0);

    for (std::size_t i = 0; i < transformed.size(); ++i) {
        const int pitch = transformed[i].midiNote * 100 +
            transformed[i].pitchCentsOffset;
        int relative = (pitch - options.tonicMidi * 100) % 1200;
        if (relative < 0) relative += 1200;
        bool inScale = false;
        for (int degree : options.scaleDegreesCents)
            if (relative == degree) inScale = true;
        assert(inScale);
        assert(transformed[i].samplePosition == source[i].samplePosition);
        assert(transformed[i].durationSamples == source[i].durationSamples);
        assert(transformed[i].velocity == source[i].velocity);
        assert(transformed[i].articulation == source[i].articulation);
    }

    // Aligning the first note to a target phrase applies one global transposition
    // before scale mapping and keeps the transformed phrase non-destructive.
    const std::vector<ArrangementSourceNote> target{
        {0, 1000, 67, 100, 0, 1.0},
        {1000, 1000, 69, 100, 0, 1.0},
    };
    options.alignFirstNoteToTargetMelody = true;
    assert(MaqamMidiTransformer::transform(
        source, target, options, transformed, summary));
    assert(summary.appliedAnchorTranspositionCents == 700);
    assert(transformed.front().midiNote == 67);
    assert(transformed.front().pitchCentsOffset == 0);

    // Missing target anchor is a validation failure and clears output.
    assert(!MaqamMidiTransformer::transform(
        source, {}, options, transformed, summary));
    assert(transformed.empty());

    // Strict adjustment limit safely rejects pitches too far from the scale.
    options.alignFirstNoteToTargetMelody = false;
    options.maximumPitchAdjustmentCents = 0;
    const std::vector<ArrangementSourceNote> outOfScale{
        {0, 1000, 61, 90, 0, 0.9}
    };
    assert(MaqamMidiTransformer::transform(
        outOfScale, {}, options, transformed, summary));
    assert(transformed.empty());
    assert(summary.rejectedByAdjustmentLimit == 1);

    MaqamMidiTransformOptions invalid = options;
    invalid.scaleDegreesCents = {100, 300, 500};
    assert(!MaqamMidiTransformer::transform(
        source, {}, invalid, transformed, summary));
    assert(transformed.empty());
    return 0;
}
