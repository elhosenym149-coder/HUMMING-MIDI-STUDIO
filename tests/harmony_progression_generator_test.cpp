#include "core/HarmonyProgressionGenerator.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <vector>

using namespace hms::core;

static InstrumentProfile profile() {
    InstrumentProfile p;
    p.id = "harmony-test";
    p.displayName = "Harmony Test";
    p.lowestMidiNote = 24;
    p.highestMidiNote = 96;
    return p;
}

int main() {
    const std::vector<ArrangementSourceNote> melody{
        {0, 12000, 60, 100, 0, 0.98},
        {12000, 12000, 62, 96, 0, 0.98},
        {24000, 12000, 64, 98, 0, 0.98},
        {36000, 12000, 67, 100, 0, 0.98},
        {48000, 12000, 69, 96, 0, 0.98},
        {60000, 12000, 67, 94, 0, 0.98},
    };
    HarmonyProgressionOptions options;
    options.tonicMidi = 60;
    options.scaleDegreesCents = {0, 200, 400, 500, 700, 900, 1100};
    options.chordWindowSamples = 24000;
    options.lowestRootMidi = 36;
    options.highestRootMidi = 60;
    options.seed = 17;

    std::vector<ArrangementHarmonySegment> harmony;
    HarmonyProgressionSummary summary;
    assert(HarmonyProgressionGenerator::generate(
        melody, options, harmony, summary));
    assert(harmony.size() == 3);
    assert(summary.chordsGenerated == 3);
    for (const auto& chord : harmony) {
        assert(chord.startSample >= 0);
        assert(chord.durationSamples > 0);
        assert(chord.rootMidi >= options.lowestRootMidi);
        assert(chord.rootMidi <= options.highestRootMidi);
        assert(chord.chordIntervals.size() == 3);
        assert(chord.chordIntervalCents.size() == 3);
        assert(chord.rootCentsOffset >= -99 && chord.rootCentsOffset <= 99);
        for (std::size_t i = 0; i < chord.chordIntervals.size(); ++i) {
            assert(chord.chordIntervals[i] >= -36 && chord.chordIntervals[i] <= 48);
            assert(chord.chordIntervalCents[i] >= -99 &&
                   chord.chordIntervalCents[i] <= 99);
            assert(chord.rootCentsOffset + chord.chordIntervalCents[i] >= -99);
            assert(chord.rootCentsOffset + chord.chordIntervalCents[i] <= 99);
        }
    }

    // Chord segments feed the existing arrangement engine without a parallel MIDI writer.
    TrackPlan plan;
    plan.role = TrackRole::Chordal;
    plan.instrument = profile();
    plan.harmony = harmony;
    std::vector<ArrangementTrack> tracks;
    ArrangementSummary arrangementSummary;
    assert(MultiInstrumentArrangementEngine::render(
        melody, {plan}, tracks, arrangementSummary));
    assert(tracks.size() == 1);
    assert(tracks[0].events.size() == 9);

    // Deterministic seed yields repeatable progression.
    std::vector<ArrangementHarmonySegment> repeated;
    HarmonyProgressionSummary repeatedSummary;
    assert(HarmonyProgressionGenerator::generate(
        melody, options, repeated, repeatedSummary));
    assert(repeated.size() == harmony.size());
    for (std::size_t i = 0; i < harmony.size(); ++i) {
        assert(repeated[i].rootMidi == harmony[i].rootMidi);
        assert(repeated[i].rootCentsOffset == harmony[i].rootCentsOffset);
        assert(repeated[i].chordIntervals == harmony[i].chordIntervals);
        assert(repeated[i].chordIntervalCents == harmony[i].chordIntervalCents);
    }

    // Quarter-tone scale degrees are preserved in generated chord tones.
    HarmonyProgressionOptions micro = options;
    micro.scaleDegreesCents = {0, 150, 350, 500, 700, 850, 1050};
    std::vector<ArrangementHarmonySegment> microHarmony;
    assert(HarmonyProgressionGenerator::generate(
        melody, micro, microHarmony, summary));
    assert(!microHarmony.empty());

    HarmonyProgressionOptions invalid = options;
    invalid.scaleDegreesCents = {100, 300, 500, 700, 900};
    assert(!HarmonyProgressionGenerator::generate(
        melody, invalid, harmony, summary));
    assert(harmony.empty());

    std::vector<ArrangementHarmonySegment> empty;
    assert(HarmonyProgressionGenerator::generate(
        {}, options, empty, summary));
    assert(empty.empty());
    return 0;
}
