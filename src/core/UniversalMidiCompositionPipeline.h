#pragma once

#include "core/CompositionVariationEngine.h"
#include "core/MultiTrackMidiProjector.h"
#include "core/StandardMidiFileWriter.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace hms::core {

struct UniversalMidiCompositionRequest {
    double sampleRate{48000.0};
    double tempoBpm{120.0};
    std::uint16_t ticksPerQuarter{480};
    std::uint32_t percussionBars{1};

    bool includeLead{true};
    bool includeChords{true};
    bool includeCounterMelody{true};
    bool includeBass{true};
    bool includePercussion{false};

    InstrumentProfile leadInstrument;
    InstrumentProfile chordInstrument;
    InstrumentProfile counterInstrument;
    InstrumentProfile bassInstrument;
    InstrumentProfile percussionInstrument;

    HarmonyProgressionOptions harmonyOptions;
    CounterMelodyOptions counterOptions;
    GroovePreset groove{GroovePreset::Maqsum4_4};
    PercussionNoteMap percussionMap;
};

struct UniversalMidiCompositionSummary {
    ArrangementSummary arrangement;
    MultiTrackMidiProjectionSummary projection;
    StandardMidiFileSummary midi;
    std::uint32_t harmonySegments{0};
    std::uint32_t counterMelodyNotes{0};
};

class UniversalMidiCompositionPipeline {
public:
    // End-to-end offline path: melody -> harmony/counter-line -> arrangement
    // -> instrument-aware MIDI projection -> Type-1 SMF bytes.
    // Call from a worker/control thread, never from the audio callback.
    static bool compose(
        const std::vector<ArrangementSourceNote>& melody,
        const UniversalMidiCompositionRequest& request,
        std::vector<std::uint8_t>& midiBytes,
        UniversalMidiCompositionSummary& summary) {
        midiBytes.clear();
        summary = {};
        if (melody.empty() || !std::isfinite(request.sampleRate) ||
            !std::isfinite(request.tempoBpm) || request.sampleRate < 8000.0 ||
            request.sampleRate > 384000.0 || request.tempoBpm < 20.0 ||
            request.tempoBpm > 300.0 || request.ticksPerQuarter < 24 ||
            request.ticksPerQuarter > 9600 ||
            (!request.includeLead && !request.includeChords &&
             !request.includeCounterMelody && !request.includeBass &&
             !request.includePercussion))
            return false;

        std::array<bool, 16> usedChannels{};
        const auto reserveProfile = [&usedChannels](const InstrumentProfile& profile) {
            if (!profile.isValid() || usedChannels[profile.midiChannel]) return false;
            usedChannels[profile.midiChannel] = true;
            return true;
        };
        if ((request.includeLead && !reserveProfile(request.leadInstrument)) ||
            (request.includeChords && !reserveProfile(request.chordInstrument)) ||
            (request.includeCounterMelody && !reserveProfile(request.counterInstrument)) ||
            (request.includeBass && !reserveProfile(request.bassInstrument)) ||
            (request.includePercussion && !reserveProfile(request.percussionInstrument)))
            return false;

        std::vector<TrackPlan> plans;
        plans.reserve(5);
        std::vector<ArrangementHarmonySegment> harmony;
        HarmonyProgressionSummary harmonySummary;
        if (request.includeChords || request.includeBass) {
            auto options = request.harmonyOptions;
            if (!HarmonyProgressionGenerator::generate(
                    melody, options, harmony, harmonySummary))
                return false;
            if (harmony.empty()) return false;
            summary.harmonySegments = static_cast<std::uint32_t>(harmony.size());
        }

        if (request.includeLead) {
            if (!request.leadInstrument.isValid()) return false;
            TrackPlan plan;
            plan.role = TrackRole::Lead;
            plan.instrument = request.leadInstrument;
            plans.push_back(std::move(plan));
        }

        if (request.includeChords) {
            if (!request.chordInstrument.isValid()) return false;
            TrackPlan plan;
            plan.role = TrackRole::Chordal;
            plan.instrument = request.chordInstrument;
            plan.harmony = harmony;
            plans.push_back(std::move(plan));
        }

        if (request.includeCounterMelody) {
            if (!request.counterInstrument.isValid()) return false;
            auto options = request.counterOptions;
            options.seed = options.seed == 0 ? 1 : options.seed;
            std::vector<ArrangementSourceNote> counter;
            CounterMelodySummary counterSummary;
            if (!CounterMelodyGenerator::generate(
                    melody, harmony, options, counter, counterSummary) ||
                counter.empty())
                return false;
            summary.counterMelodyNotes =
                static_cast<std::uint32_t>(counter.size());
            TrackPlan plan;
            plan.role = TrackRole::CounterMelody;
            plan.instrument = request.counterInstrument;
            plan.counterMelodyNotes = std::move(counter);
            plans.push_back(std::move(plan));
        }

        if (request.includeBass) {
            if (!request.bassInstrument.isValid()) return false;
            TrackPlan plan;
            plan.role = TrackRole::Bass;
            plan.instrument = request.bassInstrument;
            plan.harmony = harmony;
            plans.push_back(std::move(plan));
        }

        if (request.includePercussion) {
            if (!request.percussionInstrument.isValid()) return false;
            TrackPlan plan;
            plan.role = TrackRole::Percussion;
            plan.instrument = request.percussionInstrument;
            if (!MultiInstrumentArrangementEngine::buildRhythmPattern(
                    request.groove, request.sampleRate, request.tempoBpm,
                    request.percussionBars, request.percussionMap,
                    plan.rhythmPattern))
                return false;
            plans.push_back(std::move(plan));
        }

        std::vector<ArrangementTrack> arrangement;
        if (!MultiInstrumentArrangementEngine::render(
                melody, plans, arrangement, summary.arrangement))
            return false;

        std::vector<TrackMidiProjection> projected;
        if (!MultiTrackMidiProjector::project(
                arrangement, request.sampleRate, projected, summary.projection))
            return false;

        StandardMidiFileOptions fileOptions;
        fileOptions.sampleRate = request.sampleRate;
        fileOptions.tempoBpm = request.tempoBpm;
        fileOptions.ticksPerQuarter = request.ticksPerQuarter;
        if (!StandardMidiFileWriter::encode(
                projected, fileOptions, midiBytes, summary.midi)) {
            midiBytes.clear();
            summary = {};
            return false;
        }
        return !midiBytes.empty();
    }
};

} // namespace hms::core
