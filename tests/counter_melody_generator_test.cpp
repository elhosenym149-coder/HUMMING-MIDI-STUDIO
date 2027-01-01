#include "core/CounterMelodyGenerator.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <vector>

using namespace hms::core;

static InstrumentProfile profile() {
    InstrumentProfile p;
    p.id = "counter-test";
    p.displayName = "Counter Test";
    p.lowestMidiNote = 36;
    p.highestMidiNote = 96;
    return p;
}

static bool sameNotes(const std::vector<ArrangementSourceNote>& a,
                      const std::vector<ArrangementSourceNote>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i].samplePosition != b[i].samplePosition ||
            a[i].durationSamples != b[i].durationSamples ||
            a[i].midiNote != b[i].midiNote ||
            a[i].pitchCentsOffset != b[i].pitchCentsOffset ||
            a[i].velocity != b[i].velocity)
            return false;
    }
    return true;
}

int main() {
    const std::vector<ArrangementSourceNote> melody{
        {0, 1000, 60, 100, 0, 0.98},
        {1000, 1000, 62, 96, 0, 0.98},
        {2000, 1000, 64, 98, 0, 0.98},
        {3000, 1000, 65, 95, 0, 0.98},
        {4000, 1000, 67, 100, 0, 0.98},
        {5000, 1000, 69, 94, 0, 0.98},
        {6000, 1000, 71, 96, 0, 0.98},
        {7000, 1000, 72, 100, 0, 0.98},
    };
    ArrangementHarmonySegment harmony{0, 8000, 48, {0, 4, 7}};
    CounterMelodyOptions options;
    options.tonicMidi = 60;
    options.scaleDegreesCents = {0, 200, 400, 500, 700, 900, 1100};
    options.lowestMidiNote = 48;
    options.highestMidiNote = 84;
    options.densityPermille = 1000;
    options.maximumCounterLeapCents = 1200;
    options.seed = 42;

    std::vector<ArrangementSourceNote> counter;
    CounterMelodySummary summary;
    assert(CounterMelodyGenerator::generate(
        melody, {harmony}, options, counter, summary));
    assert(counter.size() == melody.size());
    assert(!counter.empty());
    assert(summary.sourceNotes == melody.size());
    assert(summary.generatedNotes == counter.size());

    bool differentContour = false;
    for (std::size_t i = 0; i < counter.size(); ++i) {
        const int absolute = counter[i].midiNote * 100 + counter[i].pitchCentsOffset;
        int relative = (absolute - options.tonicMidi * 100) % 1200;
        if (relative < 0) relative += 1200;
        bool inScale = false;
        for (int degree : options.scaleDegreesCents)
            if (relative == degree) inScale = true;
        assert(inScale);

        const auto lead = melody[i];
        const int leadCents = lead.midiNote * 100 + lead.pitchCentsOffset;
        const int interval = absolute - leadCents;
        assert(interval != 0 && interval % 1200 != 0);
        if (counter[i].midiNote != lead.midiNote ||
            counter[i].pitchCentsOffset != lead.pitchCentsOffset)
            differentContour = true;
    }
    assert(differentContour);

    std::vector<ArrangementSourceNote> repeated;
    CounterMelodySummary repeatedSummary;
    assert(CounterMelodyGenerator::generate(
        melody, {harmony}, options, repeated, repeatedSummary));
    assert(sameNotes(counter, repeated));

    // Explicit counter-line notes are consumed by the existing arrangement engine.
    TrackPlan counterPlan;
    counterPlan.role = TrackRole::CounterMelody;
    counterPlan.instrument = profile();
    counterPlan.counterMelodyNotes = counter;
    std::vector<ArrangementTrack> tracks;
    ArrangementSummary arrangementSummary;
    assert(MultiInstrumentArrangementEngine::render(
        melody, {counterPlan}, tracks, arrangementSummary));
    assert(tracks.size() == 1);
    assert(tracks[0].events.size() == counter.size());
    assert(tracks[0].events[0].pitchCents ==
        counter[0].midiNote * 100.0 + counter[0].pitchCentsOffset);

    // Empty explicit line preserves the legacy octave-up behavior.
    TrackPlan legacy = counterPlan;
    legacy.counterMelodyNotes.clear();
    assert(MultiInstrumentArrangementEngine::render(
        melody, {legacy}, tracks, arrangementSummary));
    assert(tracks[0].events.size() == melody.size());
    assert(tracks[0].events[0].pitchCents == 7200.0);

    CounterMelodyOptions invalid = options;
    invalid.scaleDegreesCents = {100, 300, 500};
    std::vector<ArrangementSourceNote> invalidOutput{{0, 1, 60, 90, 0, 1.0}};
    assert(!CounterMelodyGenerator::generate(
        melody, {}, invalid, invalidOutput, summary));
    assert(invalidOutput.empty());
    assert(summary.generatedNotes == 0);

    CounterMelodyOptions sparse = options;
    sparse.densityPermille = 450;
    std::vector<ArrangementSourceNote> sparseOutput;
    assert(CounterMelodyGenerator::generate(
        melody, {}, sparse, sparseOutput, summary));
    assert(!sparseOutput.empty());
    assert(sparseOutput.size() <= melody.size());
    return 0;
}
