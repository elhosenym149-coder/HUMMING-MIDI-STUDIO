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
};

// Harmony is explicit, phrase-level material. It is deliberately independent
// of the detected lead notes so accompaniment does not simply copy the melody.
struct ArrangementHarmonySegment {
    std::int64_t startSample{0};
    std::int64_t durationSamples{0};
    int rootMidi{48};
    std::vector<int> chordIntervals{0, 4, 7};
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
                           bool percussion = false) {
        int mapped = 0;
        if (!plan.instrument.mapNote(pitch, mapped)) {
            ++summary.rejectedOutOfRange;
            return;
        }
        PerformanceEvent event;
        event.kind = percussion ? EventKind::PercussionHit : EventKind::Note;
        event.origin = EventOrigin::Inferred;
        event.samplePosition = start;
        event.durationSamples = static_cast<double>(duration);
        event.pitchCents = mapped * 100.0;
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
                segment.chordIntervals.empty() || segment.chordIntervals.size() > 16)
                return false;
            for (int interval : segment.chordIntervals)
                if (interval < -36 || interval > 48) return false;
        }
        return true;
    }

public:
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

        for (const auto& plan : plans) {
            const bool harmonyRole = plan.role == TrackRole::Bass ||
                plan.role == TrackRole::Chordal || plan.role == TrackRole::Pad ||
                plan.role == TrackRole::Arpeggio;
            if (!plan.instrument.isValid() || plan.velocityScale > 200 ||
                static_cast<std::uint8_t>(plan.role) > static_cast<std::uint8_t>(TrackRole::Percussion) ||
                (plan.role == TrackRole::Arpeggio && plan.arpeggioStepSamples <= 0) ||
                (harmonyRole && !plan.harmony.empty() && !validateHarmony(plan.harmony)) ||
                (harmonyRole && plan.harmony.empty() &&
                    (plan.role == TrackRole::Chordal || plan.role == TrackRole::Pad ||
                     plan.role == TrackRole::Arpeggio) && plan.chordIntervals.empty()) ||
                (plan.role == TrackRole::Bass && (plan.bassOctaveOffset < -48 || plan.bassOctaveOffset > 0)))
                return false;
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

            ArrangementTrack track;
            track.role = plan.role;
            track.instrument = plan.instrument;

            if (plan.role == TrackRole::Lead || plan.role == TrackRole::CounterMelody) {
                for (const auto& note : source) {
                    const int pitch = note.midiNote + (plan.role == TrackRole::CounterMelody ? 12 : 0);
                    appendNote(track, plan, note.samplePosition, note.durationSamples, pitch,
                               note.velocity, note.articulation, note.confidence, summary);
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
                            segment.rootMidi + plan.bassOctaveOffset, 100, 0, 1.0, summary);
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
                        const auto arpStart = arp
                            ? segment.startSample + static_cast<std::int64_t>(i) * plan.arpeggioStepSamples
                            : start;
                        if (arp && arpStart >= segment.startSample + segment.durationSamples) continue;
                        const auto duration = arp
                            ? std::max<std::int64_t>(1, std::min(plan.arpeggioStepSamples,
                                segment.startSample + segment.durationSamples - arpStart))
                            : remaining;
                        appendNote(track, plan, arp ? arpStart : start, duration,
                            segment.rootMidi + segment.chordIntervals[i], 88, 0, 1.0, summary);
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
                        const auto start = note.samplePosition +
                            (plan.role == TrackRole::Arpeggio
                                ? static_cast<std::int64_t>(i) * plan.arpeggioStepSamples : 0);
                        if (start > std::numeric_limits<std::int64_t>::max() - 1) continue;
                        const auto duration = plan.role == TrackRole::Arpeggio
                            ? std::max<std::int64_t>(1, note.durationSamples /
                                static_cast<std::int64_t>(std::max<std::size_t>(1, tones.size())))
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
