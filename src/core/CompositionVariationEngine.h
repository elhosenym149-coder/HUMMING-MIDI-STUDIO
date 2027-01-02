#pragma once

#include "core/CounterMelodyGenerator.h"
#include "core/HarmonyProgressionGenerator.h"

#include <cstdint>
#include <vector>

namespace hms::core {

struct CompositionVariationLocks {
    bool sourceMelody{true};
    bool maqam{true};
    bool tonic{true};
    bool registerRange{true};
    bool tempo{true};
    bool meter{true};
    bool chordProgression{false};
    bool counterMelody{false};
};

struct CompositionVariationRequest {
    CompositionVariationLocks locks;
    std::uint64_t baseSeed{1};
    std::uint32_t candidateIndex{0};
    HarmonyProgressionOptions harmonyOptions;
    CounterMelodyOptions counterOptions;
    std::vector<ArrangementHarmonySegment> lockedHarmony;
    std::vector<ArrangementSourceNote> lockedCounterMelody;
};

struct CompositionVariationCandidate {
    std::uint64_t seed{0};
    std::vector<ArrangementSourceNote> sourceMelody;
    std::vector<ArrangementHarmonySegment> harmony;
    std::vector<ArrangementSourceNote> counterMelody;
    HarmonyProgressionSummary harmonySummary;
    CounterMelodySummary counterSummary;
};

class CompositionVariationEngine {
    static std::uint64_t mix(std::uint64_t x) noexcept {
        x += 0x9E3779B97F4A7C15ULL;
        x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
        x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
        return x ^ (x >> 31);
    }

public:
    // Produces a new accompaniment candidate while keeping the source melody
    // and all declared tonal/time constraints locked. This runs off the audio thread.
    static bool generate(
        const std::vector<ArrangementSourceNote>& sourceMelody,
        const CompositionVariationRequest& request,
        CompositionVariationCandidate& output) {
        output = {};
        const auto& locks = request.locks;
        // This first implementation varies accompaniment only. It must not
        // silently unlock or regenerate dimensions it cannot yet control.
        if (!locks.sourceMelody || !locks.maqam || !locks.tonic ||
            !locks.registerRange || !locks.tempo || !locks.meter)
            return false;
        if (sourceMelody.empty()) return false;

        const auto seed = mix(request.baseSeed ^
            (static_cast<std::uint64_t>(request.candidateIndex) *
             0xD6E8FEB86659FD93ULL));
        output.seed = seed;
        output.sourceMelody = sourceMelody;

        if (locks.chordProgression) {
            output.harmony = request.lockedHarmony;
        } else {
            auto options = request.harmonyOptions;
            options.seed = seed;
            if (!HarmonyProgressionGenerator::generate(
                    sourceMelody, options, output.harmony, output.harmonySummary)) {
                output = {};
                return false;
            }
        }

        if (locks.counterMelody) {
            output.counterMelody = request.lockedCounterMelody;
        } else {
            auto options = request.counterOptions;
            options.seed = mix(seed ^ 0xA0761D6478BD642FULL);
            if (!CounterMelodyGenerator::generate(
                    sourceMelody, output.harmony, options,
                    output.counterMelody, output.counterSummary)) {
                output = {};
                return false;
            }
        }
        return true;
    }
};

} // namespace hms::core
