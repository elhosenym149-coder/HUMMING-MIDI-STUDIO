#pragma once

#include "core/MultiInstrumentArrangementEngine.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

namespace hms::core {

struct CounterMelodyOptions {
    int tonicMidi{60};
    // Degree positions relative to the tonic, in cents within one octave.
    // Quarter-tone and other microtonal degrees are supported.
    std::vector<int> scaleDegreesCents{0, 200, 400, 500, 700, 900, 1100};
    int lowestMidiNote{48};
    int highestMidiNote{84};
    int minimumLeadIntervalCents{300};
    int maximumLeadIntervalCents{1200};
    int maximumCounterLeapCents{700};
    std::uint16_t densityPermille{900};
    std::uint64_t seed{1};
    bool preferContraryMotion{true};
};

struct CounterMelodySummary {
    std::uint32_t sourceNotes{0};
    std::uint32_t generatedNotes{0};
    std::uint32_t skippedForDensity{0};
    std::uint32_t skippedForNoCandidate{0};
};

class CounterMelodyGenerator {
    struct Candidate {
        int midiNote{60};
        int centsOffset{0};
        int absoluteCents{6000};
        int score{0};
    };

    static std::uint64_t mix(std::uint64_t value) noexcept {
        value += 0x9E3779B97F4A7C15ULL;
        value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ULL;
        value = (value ^ (value >> 27)) * 0x94D049BB133111EBULL;
        return value ^ (value >> 31);
    }

    static int normalizeCents(int absoluteCents, int& midiNote) noexcept {
        midiNote = static_cast<int>((absoluteCents + 50) / 100);
        int residual = absoluteCents - midiNote * 100;
        if (residual >= 50) {
            ++midiNote;
            residual -= 100;
        } else if (residual <= -50) {
            --midiNote;
            residual += 100;
        }
        return residual;
    }

    static bool validOptions(const CounterMelodyOptions& options) {
        if (options.tonicMidi < 0 || options.tonicMidi > 127 ||
            options.lowestMidiNote < 0 || options.highestMidiNote > 127 ||
            options.lowestMidiNote > options.highestMidiNote ||
            options.minimumLeadIntervalCents < 100 ||
            options.maximumLeadIntervalCents < options.minimumLeadIntervalCents ||
            options.maximumLeadIntervalCents > 2400 ||
            options.maximumCounterLeapCents < 100 ||
            options.maximumCounterLeapCents > 2400 ||
            options.densityPermille == 0 || options.densityPermille > 1000 ||
            options.scaleDegreesCents.empty() || options.scaleDegreesCents.size() > 48)
            return false;
        std::vector<int> degrees = options.scaleDegreesCents;
        std::sort(degrees.begin(), degrees.end());
        if (degrees.front() != 0 || degrees.back() >= 1200 ||
            std::adjacent_find(degrees.begin(), degrees.end()) != degrees.end())
            return false;
        return true;
    }

    static const ArrangementHarmonySegment* harmonyAt(
        const std::vector<ArrangementHarmonySegment>& harmony,
        std::int64_t samplePosition) noexcept {
        for (const auto& segment : harmony) {
            if (samplePosition >= segment.startSample &&
                samplePosition < segment.startSample + segment.durationSamples)
                return &segment;
        }
        return nullptr;
    }

    static bool chordTone(int absoluteCents,
                          const ArrangementHarmonySegment* segment) noexcept {
        if (!segment) return false;
        const int relative = absoluteCents -
            (segment->rootMidi * 100 + segment->rootCentsOffset);
        for (std::size_t i = 0; i < segment->chordIntervals.size(); ++i) {
            const int cents = relative -
                (segment->chordIntervals[i] * 100 +
                 (segment->chordIntervalCents.empty()
                    ? 0 : segment->chordIntervalCents[i]));
            if (cents >= -45 && cents <= 45) return true;
            if (cents >= 1155 && cents <= 1245) return true;
            if (cents <= -1155 && cents >= -1245) return true;
        }
        return false;
    }

    static std::vector<Candidate> candidatesFor(
        const ArrangementSourceNote& lead,
        const ArrangementSourceNote* previousLead,
        const ArrangementSourceNote* previousCounter,
        const CounterMelodyOptions& options,
        const ArrangementHarmonySegment* harmony,
        std::size_t noteIndex) {
        std::vector<Candidate> candidates;
        const int leadCents = lead.midiNote * 100 + lead.pitchCentsOffset;
        const int previousLeadCents = previousLead
            ? previousLead->midiNote * 100 + previousLead->pitchCentsOffset
            : leadCents;
        const int previousCounterCents = previousCounter
            ? previousCounter->midiNote * 100 + previousCounter->pitchCentsOffset
            : leadCents - 500;
        const int leadMotion = leadCents - previousLeadCents;
        const int preferredIntervals[] = {300, 400, 500, 700, 800, 900, 1000};

        for (int octave = -10; octave <= 10; ++octave) {
            for (int degree : options.scaleDegreesCents) {
                const long long absoluteLong =
                    static_cast<long long>(options.tonicMidi) * 100LL +
                    static_cast<long long>(octave) * 1200LL + degree;
                if (absoluteLong < 0 || absoluteLong > 12700) continue;
                const int absolute = static_cast<int>(absoluteLong);
                int midi = 0;
                const int residual = normalizeCents(absolute, midi);
                if (midi < options.lowestMidiNote || midi > options.highestMidiNote)
                    continue;
                const int interval = absolute - leadCents;
                const int distance = interval < 0 ? -interval : interval;
                if (distance < options.minimumLeadIntervalCents ||
                    distance > options.maximumLeadIntervalCents ||
                    distance % 1200 == 0)
                    continue;
                if (previousCounter && distanceFrom(absolute, previousCounterCents) >
                    options.maximumCounterLeapCents)
                    continue;

                int score = 1200;
                int intervalPenalty = std::numeric_limits<int>::max();
                for (int preferred : preferredIntervals)
                    intervalPenalty = std::min(intervalPenalty, distanceFrom(distance, preferred));
                score -= intervalPenalty;
                if (intervalPenalty <= 50) score += 180;
                if (chordTone(absolute, harmony)) score += 140;

                const int counterMotion = absolute - previousCounterCents;
                if (previousCounter && options.preferContraryMotion &&
                    leadMotion != 0 && counterMotion != 0 &&
                    ((leadMotion < 0 && counterMotion > 0) ||
                     (leadMotion > 0 && counterMotion < 0)))
                    score += 160;
                if (previousCounter && distanceFrom(counterMotion, 0) <= 300)
                    score += 80;
                if (previousCounter && absolute == previousCounterCents)
                    score -= 160;

                const auto noise = mix(options.seed ^
                    (static_cast<std::uint64_t>(noteIndex) << 32) ^
                    static_cast<std::uint64_t>(absolute));
                score += static_cast<int>(noise % 101ULL) - 50;
                candidates.push_back({midi, residual, absolute, score});
            }
        }
        std::stable_sort(candidates.begin(), candidates.end(),
            [](const Candidate& a, const Candidate& b) {
                if (a.score != b.score) return a.score > b.score;
                return a.absoluteCents < b.absoluteCents;
            });
        if (candidates.size() > 5) candidates.resize(5);
        return candidates;
    }

    static int distanceFrom(int a, int b) noexcept {
        const long long difference = static_cast<long long>(a) - b;
        return static_cast<int>(difference < 0 ? -difference : difference);
    }

public:
    // Generates a separate, maqam-constrained counter-line. This is an offline
    // worker operation, not a real-time audio callback function.
    static bool generate(
        const std::vector<ArrangementSourceNote>& melody,
        const std::vector<ArrangementHarmonySegment>& harmony,
        const CounterMelodyOptions& options,
        std::vector<ArrangementSourceNote>& output,
        CounterMelodySummary& summary) {
        output.clear();
        summary = {};
        if (!validOptions(options)) return false;
        for (const auto& note : melody) {
            if (note.samplePosition < 0 || note.durationSamples <= 0 ||
                note.samplePosition > std::numeric_limits<std::int64_t>::max() -
                    note.durationSamples ||
                note.midiNote < 0 || note.midiNote > 127 ||
                note.pitchCentsOffset < -99 || note.pitchCentsOffset > 99 ||
                note.velocity > 127 || !std::isfinite(note.confidence) ||
                note.confidence < 0.0 || note.confidence > 1.0)
                return false;
        }
        for (const auto& segment : harmony) {
            if (segment.startSample < 0 || segment.durationSamples <= 0 ||
                segment.startSample > std::numeric_limits<std::int64_t>::max() -
                    segment.durationSamples ||
                segment.rootMidi < 0 || segment.rootMidi > 127 ||
                segment.rootCentsOffset < -99 || segment.rootCentsOffset > 99 ||
                segment.chordIntervals.empty() || segment.chordIntervals.size() > 16 ||
                (!segment.chordIntervalCents.empty() &&
                 segment.chordIntervalCents.size() != segment.chordIntervals.size()))
                return false;
            for (std::size_t degree = 0; degree < segment.chordIntervals.size(); ++degree) {
                const int cents = segment.chordIntervalCents.empty()
                    ? 0 : segment.chordIntervalCents[degree];
                if (segment.chordIntervals[degree] < -36 || segment.chordIntervals[degree] > 48 ||
                    cents < -99 || cents > 99 ||
                    segment.rootCentsOffset + cents < -99 ||
                    segment.rootCentsOffset + cents > 99)
                    return false;
            }
        }

        summary.sourceNotes = static_cast<std::uint32_t>(melody.size());
        std::vector<ArrangementSourceNote> generated;
        generated.reserve(melody.size());
        for (std::size_t i = 0; i < melody.size(); ++i) {
            const auto& lead = melody[i];
            if (mix(options.seed + i * 0x9E3779B97F4A7C15ULL) % 1000ULL >=
                options.densityPermille) {
                ++summary.skippedForDensity;
                continue;
            }
            const auto* previousLead = i == 0 ? nullptr : &melody[i - 1];
            const auto* previousCounter = generated.empty() ? nullptr : &generated.back();
            const auto* segment = harmonyAt(harmony, lead.samplePosition);
            auto candidates = candidatesFor(
                lead, previousLead, previousCounter, options, segment, i);
            if (candidates.empty()) {
                ++summary.skippedForNoCandidate;
                continue;
            }
            const auto choice = static_cast<std::size_t>(
                mix(options.seed ^ (i * 0xD6E8FEB86659FD93ULL)) % candidates.size());
            const auto& selected = candidates[choice];
            auto note = lead;
            note.midiNote = selected.midiNote;
            note.pitchCentsOffset = selected.centsOffset;
            generated.push_back(note);
        }

        // Do not publish an empty counter-line when valid source material exists:
        // make one deterministic attempt at the first phrase note.
        if (generated.empty() && !melody.empty()) {
            const auto* segment = harmonyAt(harmony, melody.front().samplePosition);
            auto candidates = candidatesFor(
                melody.front(), nullptr, nullptr, options, segment, 0);
            if (!candidates.empty()) {
                auto note = melody.front();
                note.midiNote = candidates.front().midiNote;
                note.pitchCentsOffset = candidates.front().centsOffset;
                generated.push_back(note);
                const bool firstWasDensitySkipped =
                    mix(options.seed) % 1000ULL >= options.densityPermille;
                if (firstWasDensitySkipped && summary.skippedForDensity > 0)
                    --summary.skippedForDensity;
            }
        }

        summary.generatedNotes = static_cast<std::uint32_t>(generated.size());
        output.swap(generated);
        return true;
    }
};

} // namespace hms::core
