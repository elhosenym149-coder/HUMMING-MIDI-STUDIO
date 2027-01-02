#include "core/CompositionVariationEngine.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <vector>

using namespace hms::core;

static bool sameNotes(const std::vector<ArrangementSourceNote>& a,
                      const std::vector<ArrangementSourceNote>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i].samplePosition != b[i].samplePosition ||
            a[i].durationSamples != b[i].durationSamples ||
            a[i].midiNote != b[i].midiNote ||
            a[i].pitchCentsOffset != b[i].pitchCentsOffset ||
            a[i].velocity != b[i].velocity ||
            a[i].articulation != b[i].articulation)
            return false;
    }
    return true;
}

int main() {
    const std::vector<ArrangementSourceNote> melody{
        {0, 12000, 60, 100, 0, 0.98},
        {12000, 12000, 62, 96, 0, 0.98},
        {24000, 12000, 64, 98, 0, 0.98},
        {36000, 12000, 65, 95, 0, 0.98},
        {48000, 12000, 67, 100, 0, 0.98},
        {60000, 12000, 69, 94, 0, 0.98},
    };

    CompositionVariationRequest request;
    request.baseSeed = 2027;
    request.candidateIndex = 2;
    request.harmonyOptions.tonicMidi = 60;
    request.harmonyOptions.scaleDegreesCents = {0, 200, 400, 500, 700, 900, 1100};
    request.harmonyOptions.chordWindowSamples = 24000;
    request.harmonyOptions.lowestRootMidi = 36;
    request.harmonyOptions.highestRootMidi = 60;
    request.counterOptions.tonicMidi = 60;
    request.counterOptions.scaleDegreesCents = {0, 200, 400, 500, 700, 900, 1100};
    request.counterOptions.lowestMidiNote = 48;
    request.counterOptions.highestMidiNote = 84;
    request.counterOptions.maximumCounterLeapCents = 1200;
    request.counterOptions.densityPermille = 1000;

    CompositionVariationCandidate first;
    assert(CompositionVariationEngine::generate(melody, request, first));
    assert(sameNotes(first.sourceMelody, melody));
    assert(!first.harmony.empty());
    assert(!first.counterMelody.empty());

    CompositionVariationCandidate repeated;
    assert(CompositionVariationEngine::generate(melody, request, repeated));
    assert(first.seed == repeated.seed);
    assert(sameNotes(first.sourceMelody, repeated.sourceMelody));
    assert(sameNotes(first.counterMelody, repeated.counterMelody));
    assert(first.harmony.size() == repeated.harmony.size());
    for (std::size_t i = 0; i < first.harmony.size(); ++i) {
        assert(first.harmony[i].rootMidi == repeated.harmony[i].rootMidi);
        assert(first.harmony[i].chordIntervals == repeated.harmony[i].chordIntervals);
        assert(first.harmony[i].chordIntervalCents ==
               repeated.harmony[i].chordIntervalCents);
    }

    // Explicitly locked arrangement layers are reused, not regenerated.
    request.locks.chordProgression = true;
    request.locks.counterMelody = true;
    request.lockedHarmony = first.harmony;
    request.lockedCounterMelody = first.counterMelody;
    request.candidateIndex = 99;
    CompositionVariationCandidate locked;
    assert(CompositionVariationEngine::generate(melody, request, locked));
    assert(locked.harmony.size() == first.harmony.size());
    assert(sameNotes(locked.counterMelody, first.counterMelody));

    // Unsupported unlock requests fail safely instead of changing a locked brief silently.
    request.locks.maqam = false;
    assert(!CompositionVariationEngine::generate(melody, request, locked));
    assert(locked.sourceMelody.empty());
    return 0;
}
