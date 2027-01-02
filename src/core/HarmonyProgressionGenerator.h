#pragma once

#include "core/MultiInstrumentArrangementEngine.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

namespace hms::core {

struct HarmonyProgressionOptions {
    int tonicMidi{60};
    // Absolute cents from tonic within one octave. Include quarter-tone degrees.
    std::vector<int> scaleDegreesCents{0, 200, 400, 500, 700, 900, 1100};
    std::int64_t chordWindowSamples{88200};
    int lowestRootMidi{36};
    int highestRootMidi{60};
    int chordToneCount{3};
    std::uint64_t seed{1};
    bool preferTonicOnStrongCadence{true};
};

struct HarmonyProgressionSummary {
    std::uint32_t windowsAnalyzed{0};
    std::uint32_t chordsGenerated{0};
    std::uint32_t windowsWithoutMelody{0};
};

class HarmonyProgressionGenerator {
    struct Tone {
        int midi{60};
        int cents{0};
        int absoluteCents{6000};
    };

    struct Candidate {
        ArrangementHarmonySegment segment;
        int rootDegree{0};
        int score{0};
    };

    static std::uint64_t mix(std::uint64_t x) noexcept {
        x += 0x9E3779B97F4A7C15ULL;
        x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
        x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
        return x ^ (x >> 31);
    }

    static int absDiff(int a, int b) noexcept {
        const long long d = static_cast<long long>(a) - b;
        return static_cast<int>(d < 0 ? -d : d);
    }

    static Tone toTone(int absoluteCents) noexcept {
        int midi = static_cast<int>(std::floor((absoluteCents + 50.0) / 100.0));
        int residual = absoluteCents - midi * 100;
        if (residual >= 50) { ++midi; residual -= 100; }
        if (residual <= -50) { --midi; residual += 100; }
        return {midi, residual, absoluteCents};
    }

    static bool valid(const HarmonyProgressionOptions& o) {
        if (o.tonicMidi < 0 || o.tonicMidi > 127 ||
            o.chordWindowSamples <= 0 ||
            o.lowestRootMidi < 0 || o.highestRootMidi > 127 ||
            o.lowestRootMidi > o.highestRootMidi ||
            o.chordToneCount < 3 || o.chordToneCount > 5 ||
            o.scaleDegreesCents.size() < 5 || o.scaleDegreesCents.size() > 24)
            return false;
        auto degrees = o.scaleDegreesCents;
        std::sort(degrees.begin(), degrees.end());
        return degrees.front() == 0 && degrees.back() < 1200 &&
            std::adjacent_find(degrees.begin(), degrees.end()) == degrees.end();
    }

    static int pitchClassDistance(int a, int b) noexcept {
        int d = absDiff(a, b) % 1200;
        return std::min(d, 1200 - d);
    }

    static Candidate makeCandidate(
        int degreeIndex, int rootOctave, std::int64_t start, std::int64_t duration,
        const HarmonyProgressionOptions& o,
        const std::vector<ArrangementSourceNote>& melody,
        int previousRootCents, bool cadence) {
        const auto& degrees = o.scaleDegreesCents;
        const int n = static_cast<int>(degrees.size());
        const int rootAbsolute = o.tonicMidi * 100 + rootOctave * 1200 +
            degrees[degreeIndex];
        Candidate c;
        c.rootDegree = degreeIndex;
        c.segment.startSample = start;
        c.segment.durationSamples = duration;
        const auto root = toTone(rootAbsolute);
        c.segment.rootMidi = root.midi;
        c.segment.rootCentsOffset = root.cents;
        // ArrangementHarmonySegment has a legacy default triad; clear it so
        // the generated scale-stack is the only chord content.
        c.segment.chordIntervals.clear();
        c.segment.chordIntervalCents.clear();

        for (int tone = 0; tone < o.chordToneCount; ++tone) {
            const int scaleIndex = degreeIndex + tone * 2;
            const int octave = scaleIndex / n;
            const int degree = scaleIndex % n;
            const int absolute = o.tonicMidi * 100 +
                degrees[degree] + octave * 1200;
            const auto converted = toTone(absolute);
            int interval = converted.midi - root.midi;
            int cents = converted.cents - root.cents;
            while (cents > 99) { ++interval; cents -= 100; }
            while (cents < -99) { --interval; cents += 100; }
            c.segment.chordIntervals.push_back(interval);
            c.segment.chordIntervalCents.push_back(cents);
        }

        int support = 0;
        int melodyCount = 0;
        for (const auto& note : melody) {
            const auto noteEnd = note.samplePosition + note.durationSamples;
            if (noteEnd <= start || note.samplePosition >= start + duration) continue;
            ++melodyCount;
            const int noteCents = note.midiNote * 100 + note.pitchCentsOffset;
            int best = 1200;
            for (int tone = 0; tone < o.chordToneCount; ++tone) {
                const int chordCents = rootAbsolute +
                    (c.segment.chordIntervals[tone] * 100) +
                    c.segment.chordIntervalCents[tone];
                best = std::min(best, pitchClassDistance(noteCents, chordCents));
            }
            // Reward chord support without requiring every melody note to be a chord tone.
            if (best <= 55) support += 120;
            else if (best <= 110) support += 35;
            else support -= std::min(100, best / 8);
        }
        c.score = melodyCount == 0 ? -10000 : support / melodyCount;
        if (previousRootCents >= 0) {
            const int leap = absDiff(rootAbsolute, previousRootCents);
            c.score -= leap / 18;
            if (leap <= 500) c.score += 35;
        }
        if (cadence && o.preferTonicOnStrongCadence && degreeIndex == 0)
            c.score += 100;
        if (degreeIndex == 0) c.score += 12;
        c.score += static_cast<int>(mix(o.seed ^
            static_cast<std::uint64_t>(start) ^
            static_cast<std::uint64_t>(degreeIndex * 7919)) % 31ULL) - 15;
        return c;
    }

public:
    // Builds one maqam-derived chord candidate per populated time window.
    // The result is phrase-level harmony data consumed by MultiInstrumentArrangementEngine.
    static bool generate(
        const std::vector<ArrangementSourceNote>& melody,
        const HarmonyProgressionOptions& options,
        std::vector<ArrangementHarmonySegment>& output,
        HarmonyProgressionSummary& summary) {
        output.clear();
        summary = {};
        if (!valid(options)) return false;
        std::int64_t lastEnd = 0;
        for (const auto& note : melody) {
            if (note.samplePosition < 0 || note.durationSamples <= 0 ||
                note.samplePosition > std::numeric_limits<std::int64_t>::max() -
                    note.durationSamples ||
                note.midiNote < 0 || note.midiNote > 127 ||
                note.pitchCentsOffset < -99 || note.pitchCentsOffset > 99 ||
                note.velocity > 127 || !std::isfinite(note.confidence) ||
                note.confidence < 0.0 || note.confidence > 1.0)
                return false;
            lastEnd = std::max(lastEnd, note.samplePosition + note.durationSamples);
        }
        if (melody.empty()) return true;

        const auto window = options.chordWindowSamples;
        std::vector<ArrangementHarmonySegment> generated;
        int previousRoot = -1;
        for (std::int64_t start = 0; start < lastEnd;) {
            const auto duration = std::min(window, lastEnd - start);
            ++summary.windowsAnalyzed;
            bool populated = false;
            for (const auto& note : melody) {
                if (note.samplePosition < start + duration &&
                    note.samplePosition + note.durationSamples > start) {
                    populated = true;
                    break;
                }
            }
            if (!populated) {
                ++summary.windowsWithoutMelody;
                start += duration;
                continue;
            }

            std::vector<Candidate> candidates;
            for (int degree = 0;
                 degree < static_cast<int>(options.scaleDegreesCents.size()); ++degree) {
                for (int octave = -4; octave <= 4; ++octave) {
                    const int root = toTone(options.tonicMidi * 100 +
                        octave * 1200 + options.scaleDegreesCents[degree]).midi;
                    if (root < options.lowestRootMidi || root > options.highestRootMidi)
                        continue;
                    candidates.push_back(makeCandidate(
                        degree, octave, start, duration, options, melody, previousRoot,
                        start + duration >= lastEnd));
                }
            }
            if (candidates.empty()) return false;
            std::stable_sort(candidates.begin(), candidates.end(),
                [](const Candidate& a, const Candidate& b) {
                    if (a.score != b.score) return a.score > b.score;
                    return a.rootDegree < b.rootDegree;
                });
            const auto choice = static_cast<std::size_t>(
                mix(options.seed ^ static_cast<std::uint64_t>(start)) %
                std::min<std::size_t>(3, candidates.size()));
            const auto& selected = candidates[choice];
            previousRoot = selected.segment.rootMidi * 100 +
                selected.segment.rootCentsOffset;
            generated.push_back(selected.segment);
            ++summary.chordsGenerated;
            start += duration;
        }
        output.swap(generated);
        return true;
    }
};

} // namespace hms::core
