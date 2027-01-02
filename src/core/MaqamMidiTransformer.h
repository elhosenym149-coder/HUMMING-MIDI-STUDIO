#pragma once

#include "core/MultiInstrumentArrangementEngine.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

namespace hms::core {

struct MaqamMidiTransformOptions {
    int tonicMidi{60};
    std::vector<int> scaleDegreesCents{0, 200, 400, 500, 700, 900, 1100};
    int lowestMidiNote{0};
    int highestMidiNote{127};
    int maximumPitchAdjustmentCents{1200};
    bool alignFirstNoteToTargetMelody{false};
};

struct MaqamMidiTransformSummary {
    std::uint32_t sourceNotes{0};
    std::uint32_t transformedNotes{0};
    std::uint32_t changedPitches{0};
    std::uint32_t rejectedByAdjustmentLimit{0};
    int appliedAnchorTranspositionCents{0};
};

class MaqamMidiTransformer {
    static bool valid(const MaqamMidiTransformOptions& o) {
        if (o.tonicMidi < 0 || o.tonicMidi > 127 ||
            o.lowestMidiNote < 0 || o.highestMidiNote > 127 ||
            o.lowestMidiNote > o.highestMidiNote ||
            o.maximumPitchAdjustmentCents < 0 ||
            o.maximumPitchAdjustmentCents > 4800 ||
            o.scaleDegreesCents.empty() || o.scaleDegreesCents.size() > 48)
            return false;
        auto degrees = o.scaleDegreesCents;
        std::sort(degrees.begin(), degrees.end());
        return degrees.front() == 0 && degrees.back() < 1200 &&
            std::adjacent_find(degrees.begin(), degrees.end()) == degrees.end();
    }

    static int absDiff(int a, int b) noexcept {
        const long long d = static_cast<long long>(a) - b;
        return static_cast<int>(d < 0 ? -d : d);
    }

    static int nearestScalePitch(int desiredCents,
                                 const MaqamMidiTransformOptions& o) {
        int best = -1;
        int bestDistance = std::numeric_limits<int>::max();
        int bestRegisterDistance = std::numeric_limits<int>::max();
        const int tonicCents = o.tonicMidi * 100;
        for (int octave = -12; octave <= 12; ++octave) {
            for (int degree : o.scaleDegreesCents) {
                const int candidate = tonicCents + octave * 1200 + degree;
                const int midi = static_cast<int>(std::floor((candidate + 50.0) / 100.0));
                if (midi < o.lowestMidiNote || midi > o.highestMidiNote) continue;
                const int distance = absDiff(candidate, desiredCents);
                const int registerDistance = absDiff(candidate, desiredCents);
                if (distance < bestDistance ||
                    (distance == bestDistance && registerDistance < bestRegisterDistance)) {
                    best = candidate;
                    bestDistance = distance;
                    bestRegisterDistance = registerDistance;
                }
            }
        }
        return best;
    }

public:
    // Non-destructive offline transformation. Timing, duration, velocity and
    // articulation are retained; only pitch is changed.
    static bool transform(
        const std::vector<ArrangementSourceNote>& source,
        const std::vector<ArrangementSourceNote>& targetMelody,
        const MaqamMidiTransformOptions& options,
        std::vector<ArrangementSourceNote>& output,
        MaqamMidiTransformSummary& summary) {
        output.clear();
        summary = {};
        if (!valid(options)) return false;
        if (options.alignFirstNoteToTargetMelody &&
            (source.empty() || targetMelody.empty()))
            return false;

        const auto validateNotes = [](const std::vector<ArrangementSourceNote>& notes) {
            for (const auto& note : notes) {
                if (note.samplePosition < 0 || note.durationSamples <= 0 ||
                    note.samplePosition > std::numeric_limits<std::int64_t>::max() -
                        note.durationSamples ||
                    note.midiNote < 0 || note.midiNote > 127 ||
                    note.pitchCentsOffset < -99 || note.pitchCentsOffset > 99 ||
                    note.velocity > 127 || !std::isfinite(note.confidence) ||
                    note.confidence < 0.0 || note.confidence > 1.0)
                    return false;
            }
            return true;
        };
        if (!validateNotes(source) || !validateNotes(targetMelody)) return false;

        int transposition = 0;
        if (options.alignFirstNoteToTargetMelody) {
            transposition =
                targetMelody.front().midiNote * 100 + targetMelody.front().pitchCentsOffset -
                (source.front().midiNote * 100 + source.front().pitchCentsOffset);
        }

        std::vector<ArrangementSourceNote> transformed;
        transformed.reserve(source.size());
        summary.sourceNotes = static_cast<std::uint32_t>(source.size());
        summary.appliedAnchorTranspositionCents = transposition;

        for (const auto& original : source) {
            const int originalPitch =
                original.midiNote * 100 + original.pitchCentsOffset;
            const int desiredPitch = originalPitch + transposition;
            const int mappedPitch = nearestScalePitch(desiredPitch, options);
            if (mappedPitch < 0 ||
                absDiff(mappedPitch, desiredPitch) >
                    options.maximumPitchAdjustmentCents) {
                ++summary.rejectedByAdjustmentLimit;
                continue;
            }

            int midi = static_cast<int>(std::floor((mappedPitch + 50.0) / 100.0));
            int cents = mappedPitch - midi * 100;
            if (cents >= 50) { ++midi; cents -= 100; }
            if (cents <= -50) { --midi; cents += 100; }
            if (midi < options.lowestMidiNote || midi > options.highestMidiNote) {
                ++summary.rejectedByAdjustmentLimit;
                continue;
            }

            auto note = original;
            note.midiNote = midi;
            note.pitchCentsOffset = cents;
            if (midi * 100 + cents != originalPitch)
                ++summary.changedPitches;
            transformed.push_back(note);
        }
        summary.transformedNotes = static_cast<std::uint32_t>(transformed.size());
        output.swap(transformed);
        return true;
    }
};

} // namespace hms::core
