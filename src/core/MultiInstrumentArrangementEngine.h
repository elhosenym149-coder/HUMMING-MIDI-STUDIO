#pragma once

#include "core/InstrumentProfile.h"
#include "core/PerformanceEventModel.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

namespace hms::core {

enum class TrackRole : std::uint8_t {
    Lead, Bass, Chordal, Arpeggio, Pad, CounterMelody, Percussion
};

struct ArrangementSourceNote {
    std::int64_t samplePosition{0};
    std::int64_t durationSamples{0};
    int midiNote{60};
    std::uint8_t velocity{96};
    std::uint16_t articulation{0};
    double confidence{1.0};
    // Optional microtonal residual relative to the nearest MIDI key, in cents.
    int pitchCentsOffset{0};
};

// Harmony is explicit, phrase-level material. It is deliberately independent
// of the detected lead notes so accompaniment does not simply copy the melody.
struct ArrangementHarmonySegment {
    std::int64_t startSample{0};
    std::int64_t durationSamples{0};
    int rootMidi{48};
    std::vector<int> chordIntervals{0, 4, 7};
    // Optional cents offsets parallel to chordIntervals; supports maqam tones.
    // Values are relative cents and are normalized to the nearest MIDI key.
    int rootCentsOffset{0};
    std::vector<int> chordIntervalCents;
};

// Rhythm steps are relative to the beginning of the arrangement. For a
// percussion lane midiNote is a GM/percussion-map note, not a source melody pitch.
struct RhythmPatternStep {
    std::int64_t offsetSamples{0};
    std::int64_t durationSamples{0};
    int midiNote{36};
    std::uint8_t velocityScale{100};
};

enum class GroovePreset : std::uint8_t {
    Maqsum4_4, Saidi4_4, Malfuf2_4, Wahda4_4, StraightPop4_4
};

// MIDI note mapping is configurable because Arabic percussion libraries do not
// share one universal note map. Defaults are GM-style placeholders.
struct PercussionNoteMap {
    int dum{36};
    int tek{38};
    int kick{36};
    int snare{38};
    int closedHat{42};
};

struct TrackPlan {
    TrackRole role{TrackRole::Lead};
    InstrumentProfile instrument;
    // Legacy fallback when no explicit harmony segments are supplied.
    std::vector<int> chordIntervals{0, 3, 7};
    std::int64_t arpeggioStepSamples{11025};
    std::uint8_t velocityScale{100};
    std::vector<ArrangementHarmonySegment> harmony;
    // Explicit independently generated line. Empty retains the legacy octave-up fallback.
    std::vector<ArrangementSourceNote> counterMelodyNotes;
    std::vector<RhythmPatternStep> rhythmPattern;
    int bassOctaveOffset{-24};
    // Optional stagger in samples for chordal/guitar strums; empty = block chord.
    std::vector<std::int64_t> strumOffsetsSamples;
};

struct ArrangementTrack {
    TrackRole role{TrackRole::Lead};
    InstrumentProfile instrument;
    std::vector<PerformanceEvent> events;
};

struct ArrangementSummary {
    std::uint32_t sourceNotes{0};
    std::uint32_t generatedNotes{0};
    std::uint32_t rejectedOutOfRange{0};
};

class MultiInstrumentArrangementEngine {
    static bool validEnd(std::int64_t start, std::int64_t duration) noexcept {
        return start >= 0 && duration > 0 &&
            start <= std::numeric_limits<std::int64_t>::max() - duration;
    }

    static void appendNote(ArrangementTrack& track, const TrackPlan& plan,
                           std::int64_t start, std::int64_t duration, int pitch,
                           std::uint8_t velocity, std::uint16_t articulation,
                           double confidence, ArrangementSummary& summary,
                           bool percussion = false, double pitchOffsetCents = 0.0) {
        if (!std::isfinite(pitchOffsetCents) || pitchOffsetCents < -99.0 ||
            pitchOffsetCents > 99.0) {
            ++summary.rejectedOutOfRange;
            return;
        }
        int keyPitch = pitch;
        double residualCents = pitchOffsetCents;
        if (residualCents >= 50.0) {
            ++keyPitch;
            residualCents -= 100.0;
        } else if (residualCents <= -50.0) {
            --keyPitch;
            residualCents += 100.0;
        }
        int mapped = 0;
        if (!plan.instrument.mapNote(keyPitch, mapped)) {
            ++summary.rejectedOutOfRange;
            return;
        }
        PerformanceEvent event;
        event.kind = percussion ? EventKind::PercussionHit : EventKind::Note;
        event.origin = EventOrigin::Inferred;
        event.samplePosition = start;
        event.durationSamples = static_cast<double>(duration);
        event.pitchCents = mapped * 100.0 + residualCents;
        event.velocity = static_cast<std::uint8_t>(std::min(127,
            static_cast<int>(velocity) * static_cast<int>(plan.velocityScale) / 100));
        event.channel = plan.instrument.midiChannel;
        event.articulation = articulation;
        event.confidence = confidence;
        track.events.push_back(event);
        ++summary.generatedNotes;
    }

    static bool validateHarmony(const std::vector<ArrangementHarmonySegment>& harmony) {
        for (const auto& segment : harmony) {
            if (!validEnd(segment.startSample, segment.durationSamples) ||
                segment.rootMidi < 0 || segment.rootMidi > 127 ||
                segment.chordIntervals.empty() || segment.chordIntervals.size() > 16 ||
                segment.rootCentsOffset < -99 || segment.rootCentsOffset > 99 ||
                (!segment.chordIntervalCents.empty() &&
                 segment.chordIntervalCents.size() != segment.chordIntervals.size()))
                return false;
            for (std::size_t i = 0; i < segment.chordIntervals.size(); ++i) {
                if (segment.chordIntervals[i] < -36 || segment.chordIntervals[i] > 48)
                    return false;
                const int cents = segment.chordIntervalCents.empty()
                    ? 0 : segment.chordIntervalCents[i];
                if (cents < -99 || cents > 99 ||
                    segment.rootCentsOffset + cents < -99 ||
                    segment.rootCentsOffset + cents > 99)
                    return false;
            }
        }
        return true;
    }

    static bool validatePlan(const TrackPlan& plan,
                             std::int64_t arrangementStart) noexcept {
        const bool harmonyRole = plan.role == TrackRole::Bass ||
            plan.role == TrackRole::Chordal || plan.role == TrackRole::Pad ||
            plan.role == TrackRole::Arpeggio;
        if (!plan.instrument.isValid() || plan.velocityScale > 200 ||
            static_cast<std::uint8_t>(plan.role) >
                static_cast<std::uint8_t>(TrackRole::Percussion) ||
            (plan.role == TrackRole::Arpeggio && plan.arpeggioStepSamples <= 0) ||
            (harmonyRole && !plan.harmony.empty() && !validateHarmony(plan.harmony)) ||
            (harmonyRole && plan.harmony.empty() &&
                (plan.role == TrackRole::Chordal || plan.role == TrackRole::Pad ||
                 plan.role == TrackRole::Arpeggio) && plan.chordIntervals.empty()) ||
            (plan.role == TrackRole::Bass &&
                (plan.bassOctaveOffset < -48 || plan.bassOctaveOffset > 0)))
            return false;
        if (plan.role == TrackRole::CounterMelody) {
            for (const auto& note : plan.counterMelodyNotes) {
                if (!validEnd(note.samplePosition, note.durationSamples) ||
                    note.midiNote < 0 || note.midiNote > 127 ||
                    note.pitchCentsOffset < -99 || note.pitchCentsOffset > 99 ||
                    note.velocity > 127 || !std::isfinite(note.confidence) ||
                    note.confidence < 0.0 || note.confidence > 1.0)
                    return false;
            }
        }
        for (const auto& step : plan.rhythmPattern) {
            if (step.offsetSamples < 0 || step.durationSamples <= 0 ||
                step.midiNote < 0 || step.midiNote > 127 ||
                step.velocityScale > 200 ||
                arrangementStart > std::numeric_limits<std::int64_t>::max() - step.offsetSamples ||
                arrangementStart + step.offsetSamples >
                    std::numeric_limits<std::int64_t>::max() - step.durationSamples)
                return false;
        }
        for (auto offset : plan.strumOffsetsSamples)
            if (offset < 0) return false;
        return true;
    }

public:
    // Builds a tempo-derived groove independently of lead note positions/pitches.
    static bool buildRhythmPattern(GroovePreset preset, double sampleRate,
                                   double tempoBpm, std::uint32_t bars,
                                   const PercussionNoteMap& noteMap,
                                   std::vector<RhythmPatternStep>& output) {
        output.clear();
        if (!std::isfinite(sampleRate) || sampleRate < 8000.0 ||
            sampleRate > 384000.0 || !std::isfinite(tempoBpm) ||
            tempoBpm < 20.0 || tempoBpm > 300.0 || bars == 0 || bars > 256)
            return false;
        const int mapNotes[] = {noteMap.dum, noteMap.tek, noteMap.kick,
                                noteMap.snare, noteMap.closedHat};
        for (int note : mapNotes)
            if (note < 0 || note > 127) return false;

        struct Hit { int slot; int note; std::uint8_t velocity; };
        std::vector<Hit> hits;
        int beatsPerBar = 4;
        switch (preset) {
            case GroovePreset::Maqsum4_4:
                hits = {{0,noteMap.dum,112},{2,noteMap.tek,82},
                        {3,noteMap.tek,70},{4,noteMap.dum,104},
                        {6,noteMap.tek,88},{7,noteMap.tek,68}};
                break;
            case GroovePreset::Saidi4_4:
                hits = {{0,noteMap.dum,116},{2,noteMap.tek,82},
                        {3,noteMap.dum,92},{4,noteMap.dum,106},
                        {6,noteMap.tek,88},{7,noteMap.tek,72}};
                break;
            case GroovePreset::Malfuf2_4:
                beatsPerBar = 2;
                hits = {{0,noteMap.dum,112},{1,noteMap.tek,76},
                        {2,noteMap.tek,92},{3,noteMap.tek,74}};
                break;
            case GroovePreset::Wahda4_4:
                hits = {{0,noteMap.dum,112},{4,noteMap.tek,78}};
                break;
            case GroovePreset::StraightPop4_4:
                for (int slot = 0; slot < 8; ++slot)
                    hits.push_back({slot,noteMap.closedHat,
                        static_cast<std::uint8_t>(slot % 2 == 0 ? 68 : 48)});
                hits.push_back({0,noteMap.kick,112});
                hits.push_back({4,noteMap.kick,104});
                hits.push_back({2,noteMap.snare,96});
                hits.push_back({6,noteMap.snare,100});
                break;
            default: return false;
        }

        const long double samplesPerBeat =
            static_cast<long double>(sampleRate) * 60.0L / tempoBpm;
        const auto beatSamples = static_cast<std::int64_t>(std::llround(samplesPerBeat));
        if (beatSamples <= 0 || beatSamples > std::numeric_limits<std::int64_t>::max() / 2)
            return false;
        const auto eighthSamples = std::max<std::int64_t>(1, beatSamples / 2);
        const auto barSamples = beatSamples * beatsPerBar;
        if (barSamples <= 0 || static_cast<std::uint64_t>(barSamples) >
            static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) / bars)
            return false;
        const auto hitDuration = std::max<std::int64_t>(1,
            static_cast<std::int64_t>(std::llround(sampleRate * 0.09)));
        output.reserve(static_cast<std::size_t>(bars) * hits.size());
        for (std::uint32_t bar = 0; bar < bars; ++bar) {
            const auto barStart = static_cast<std::int64_t>(bar) * barSamples;
            for (const auto& hit : hits) {
                if (hit.slot < 0 || hit.slot >= beatsPerBar * 2) return false;
                const auto offset = barStart +
                    static_cast<std::int64_t>(hit.slot) * eighthSamples;
                output.push_back({offset, hitDuration, hit.note, hit.velocity});
            }
        }
        std::stable_sort(output.begin(), output.end(),
            [](const RhythmPatternStep& a, const RhythmPatternStep& b) {
                return a.offsetSamples < b.offsetSamples;
            });
        return true;
    }

    // Deterministic offline arrangement. Call from a worker/control thread,
    // never from the real-time audio callback.
    static bool render(const std::vector<ArrangementSourceNote>& source,
                       const std::vector<TrackPlan>& plans,
                       std::vector<ArrangementTrack>& output,
                       ArrangementSummary& summary) {
        output.clear();
        summary = {};
        for (const auto& note : source) {
            if (!validEnd(note.samplePosition, note.durationSamples) ||
                note.midiNote < 0 || note.midiNote > 127 || note.velocity > 127 ||
                !std::isfinite(note.confidence) || note.confidence < 0.0 || note.confidence > 1.0)
                return false;
        }
        summary.sourceNotes = static_cast<std::uint32_t>(source.size());
        std::int64_t arrangementStart = 0;
        if (!source.empty()) arrangementStart = source.front().samplePosition;
        for (const auto& note : source) arrangementStart = std::min(arrangementStart, note.samplePosition);

        // Validate every lane before generating any output. This makes render()
        // transactional: a bad later lane cannot leave a partial arrangement behind.
        for (const auto& plan : plans) {
            if (!validatePlan(plan, arrangementStart)) {
                output.clear();
                summary = {};
                return false;
            }
        }

        for (const auto& plan : plans) {
            ArrangementTrack track;
            track.role = plan.role;
            track.instrument = plan.instrument;

            if (plan.role == TrackRole::Lead || plan.role == TrackRole::CounterMelody) {
                const bool explicitCounter = plan.role == TrackRole::CounterMelody &&
                    !plan.counterMelodyNotes.empty();
                const auto& line = explicitCounter ? plan.counterMelodyNotes : source;
                for (const auto& note : line) {
                    const int pitch = note.midiNote +
                        (plan.role == TrackRole::CounterMelody && !explicitCounter ? 12 : 0);
                    appendNote(track, plan, note.samplePosition, note.durationSamples, pitch,
                               note.velocity, note.articulation, note.confidence, summary,
                               false, note.pitchCentsOffset);
                }
            } else if (plan.role == TrackRole::Percussion) {
                if (!plan.rhythmPattern.empty()) {
                    for (const auto& step : plan.rhythmPattern) {
                        const auto velocity = static_cast<std::uint8_t>(std::min(127,
                            static_cast<int>(step.velocityScale) * 127 / 100));
                        appendNote(track, plan, arrangementStart + step.offsetSamples,
                            step.durationSamples, step.midiNote, velocity, 0, 1.0,
                            summary, true);
                    }
                } else {
                    // Compatibility fallback only. Real drum grooves must provide
                    // an explicit rhythmPattern and are independent of melody pitches.
                    for (const auto& note : source)
                        appendNote(track, plan, note.samplePosition, note.durationSamples,
                            note.midiNote, note.velocity, note.articulation,
                            note.confidence, summary, true);
                }
            } else if (!plan.harmony.empty()) {
                for (const auto& segment : plan.harmony) {
                    if (plan.role == TrackRole::Bass) {
                        appendNote(track, plan, segment.startSample, segment.durationSamples,
                            segment.rootMidi + plan.bassOctaveOffset, 100, 0, 1.0,
                            summary, false, segment.rootCentsOffset);
                        continue;
                    }
                    const auto count = segment.chordIntervals.size();
                    for (std::size_t i = 0; i < count; ++i) {
                        const auto strum = plan.role == TrackRole::Chordal &&
                            i < plan.strumOffsetsSamples.size() ? plan.strumOffsetsSamples[i] : 0;
                        if (strum >= segment.durationSamples) continue;
                        const auto start = segment.startSample + strum;
                        const auto remaining = segment.durationSamples - strum;
                        const bool arp = plan.role == TrackRole::Arpeggio;
                        // Bound the multiplication before evaluating it: malformed
                        // plans may contain a huge step and segments may start near
                        // INT64_MAX. Keep every generated arp event inside the segment.
                        const auto stepIndex = static_cast<std::int64_t>(i);
                        if (arp && stepIndex > 0 &&
                            plan.arpeggioStepSamples > (segment.durationSamples - 1) / stepIndex)
                            continue;
                        const auto arpStart = arp
                            ? segment.startSample + stepIndex * plan.arpeggioStepSamples
                            : start;
                        if (arp && arpStart >= segment.startSample + segment.durationSamples) continue;
                        const auto duration = arp
                            ? std::max<std::int64_t>(1, std::min(plan.arpeggioStepSamples,
                                segment.startSample + segment.durationSamples - arpStart))
                            : remaining;
                        appendNote(track, plan, arp ? arpStart : start, duration,
                            segment.rootMidi + segment.chordIntervals[i], 88, 0, 1.0,
                            summary, false, segment.rootCentsOffset +
                                (segment.chordIntervalCents.empty()
                                    ? 0 : segment.chordIntervalCents[i]));
                    }
                }
            } else {
                // Legacy behavior retained for existing projects. New arrangement
                // workflows should always supply explicit harmony and drum patterns.
                for (const auto& note : source) {
                    std::vector<int> tones;
                    switch (plan.role) {
                        case TrackRole::Bass: tones = {note.midiNote + plan.bassOctaveOffset}; break;
                        case TrackRole::Chordal:
                        case TrackRole::Pad:
                        case TrackRole::Arpeggio:
                            for (int interval : plan.chordIntervals) tones.push_back(note.midiNote + interval);
                            break;
                        default: break;
                    }
                    for (std::size_t i = 0; i < tones.size(); ++i) {
                        auto start = note.samplePosition;
                        std::int64_t offset = 0;
                        if (plan.role == TrackRole::Arpeggio && i > 0) {
                            const auto stepIndex = static_cast<std::int64_t>(i);
                            // Avoid signed overflow when an imported plan carries an
                            // extreme arpeggio step and the source starts late.
                            if (plan.arpeggioStepSamples >
                                (std::numeric_limits<std::int64_t>::max() - note.samplePosition) / stepIndex)
                                continue;
                            offset = stepIndex * plan.arpeggioStepSamples;
                            // A legacy arpeggio must stay inside its source note.
                            if (offset >= note.durationSamples) continue;
                            start += offset;
                        }
                        const auto duration = plan.role == TrackRole::Arpeggio
                            ? std::min(note.durationSamples - offset,
                                plan.arpeggioStepSamples)
                            : note.durationSamples;
                        appendNote(track, plan, start, duration, tones[i], note.velocity,
                            note.articulation, note.confidence, summary);
                    }
                }
            }

            std::stable_sort(track.events.begin(), track.events.end(),
                [](const PerformanceEvent& a, const PerformanceEvent& b) {
                    return a.samplePosition < b.samplePosition;
                });
            output.push_back(std::move(track));
        }
        return true;
    }
};

} // namespace hms::core
