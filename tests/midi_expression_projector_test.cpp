#include "core/MidiExpressionProjector.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <vector>

int main() {
    using namespace hms::core;
    auto fail = [](const char* message) {
        std::cerr << "MIDI projection contract failure: " << message << '\n';
        return 1;
    };
    PerformanceTake percussionTake;
    percussionTake.sampleRate = 44100.0;
    PerformanceEvent kick;
    kick.kind = EventKind::PercussionHit;
    kick.samplePosition = 100;
    kick.durationSamples = 2205;
    kick.pitchCents = 3600.0; // GM Bass Drum 1
    kick.velocity = 100;
    kick.confidence = 0.99;
    if (!percussionTake.append(kick)) return fail("could not append percussion hit");
    std::vector<MidiProjectionEvent> percussionMidi;
    MidiProjectionSummary percussionSummary;
    if (!MidiExpressionProjector::project(percussionTake, percussionMidi, percussionSummary))
        return fail("percussion projection rejected valid hit");
    if (percussionSummary.notes != 1) return fail("percussion hit was not counted as a note");
    if (percussionMidi.size() != 2) return fail("percussion hit did not produce note-on/off");
    if (percussionMidi[0].kind != MidiProjectionKind::NoteOn || percussionMidi[0].data1 != 36)
        return fail("incorrect percussion note-on");
    if (percussionMidi[1].kind != MidiProjectionKind::NoteOff || percussionMidi[1].data1 != 36)
        return fail("incorrect percussion note-off");

    PerformanceTake take;
    take.sampleRate = 48000.0;

    PerformanceEvent note{};
    note.kind = EventKind::Note;
    note.samplePosition = 1000;
    note.durationSamples = 48000;
    note.pitchCents = 6050.0;
    note.velocity = 101;
    note.confidence = 0.95;
    if (!take.append(note)) return fail("could not append note");

    PerformanceEvent pitch{};
    pitch.kind = EventKind::Pitch;
    pitch.samplePosition = 24000;
    pitch.pitchCents = 6075.0;
    pitch.confidence = 0.9;
    if (!take.append(pitch)) return fail("could not append pitch");

    PerformanceEvent dynamics{};
    dynamics.kind = EventKind::Dynamics;
    dynamics.samplePosition = 12000;
    dynamics.value = 0.7;
    dynamics.confidence = 0.9;
    if (!take.append(dynamics)) return fail("could not append dynamics");

    PerformanceEvent vibrato{};
    vibrato.kind = EventKind::Articulation;
    vibrato.samplePosition = 30000;
    vibrato.durationSamples = 6000;
    vibrato.value = 35.0;
    vibrato.articulation = static_cast<std::uint16_t>(ArticulationKind::Vibrato);
    vibrato.confidence = 0.8;
    if (!take.append(vibrato)) return fail("could not append vibrato");

    std::vector<MidiProjectionEvent> midi;
    MidiProjectionSummary summary{};
    MidiProjectionConfig config{};
    config.channel = 2;
    config.pitchBendRangeSemitones = 2;
    if (!MidiExpressionProjector::project(take, midi, summary, config))
        return fail("base projection rejected valid take/config");

    if (summary.notes != 1 || summary.pitchBends != 3 ||
        summary.controlChanges != 9 || midi.size() != 14) {
        std::cerr << "base counts: notes=" << summary.notes
                  << " bends=" << summary.pitchBends
                  << " CC=" << summary.controlChanges
                  << " events=" << midi.size() << '\n';
        return fail("unexpected base projection counts");
    }
    const auto firstNoteOn = std::find_if(midi.begin(), midi.end(),
        [](const MidiProjectionEvent& event) {
            return event.kind == MidiProjectionKind::NoteOn;
        });
    if (firstNoteOn == midi.end() || firstNoteOn->data1 != 61 ||
        firstNoteOn->channel != 2 || firstNoteOn->data2 != 101)
        return fail("incorrect note-on projection");

    bool foundBend = false, foundNonCenteredBend = false;
    bool foundExpression = false, foundVibrato = false;
    for (const auto& event : midi) {
        if (event.kind == MidiProjectionKind::PitchBend) {
            foundBend = true;
            foundNonCenteredBend = foundNonCenteredBend || event.data2 != 8192;
        }
        if (event.kind == MidiProjectionKind::ControlChange && event.data1 == 11)
            foundExpression = foundExpression || event.data2 == 89;
        if (event.kind == MidiProjectionKind::ControlChange && event.data1 == 1)
            foundVibrato = foundVibrato || event.data2 > 0;
    }
    if (!foundBend || !foundNonCenteredBend || !foundExpression || !foundVibrato)
        return fail("missing non-centered pitch bend, expression, or vibrato CC");

    const std::uint8_t expectedRpnControllers[] = {101, 100, 6, 38, 101, 100};
    const std::uint16_t expectedRpnValues[] = {0, 0, 2, 0, 127, 127};
    std::size_t rpnIndex = 0;
    for (const auto& event : midi) {
        if (event.kind != MidiProjectionKind::ControlChange ||
            (event.data1 != 101 && event.data1 != 100 &&
             event.data1 != 6 && event.data1 != 38)) continue;
        if (rpnIndex >= 6 || event.samplePosition != 0 ||
            event.data1 != expectedRpnControllers[rpnIndex] ||
            event.data2 != expectedRpnValues[rpnIndex])
            return fail("incorrect MIDI RPN pitch-bend sensitivity setup");
        ++rpnIndex;
    }
    if (rpnIndex != 6) return fail("missing MIDI RPN pitch-bend sensitivity setup");
    bool staticBendAtOnset = false, bendResetAtEnd = false;
    for (const auto& event : midi) {
        if (event.kind != MidiProjectionKind::PitchBend) continue;
        if (event.samplePosition == 1000 && event.data2 != 8192)
            staticBendAtOnset = true;
        if (event.samplePosition == 49000 && event.data2 == 8192)
            bendResetAtEnd = true;
    }
    if (!staticBendAtOnset || !bendResetAtEnd)
        return fail("static microtonal note bend or end reset missing");

    PerformanceTake conflicting;
    conflicting.sampleRate = 48000.0;
    PerformanceEvent quarterTone = note;
    quarterTone.pitchCents = 6050.0;
    PerformanceEvent equalTone = note;
    equalTone.pitchCents = 6000.0;
    if (!conflicting.append(quarterTone) || !conflicting.append(equalTone))
        return fail("could not build overlapping bend-conflict test");
    if (MidiExpressionProjector::project(conflicting, midi, summary, config))
        return fail("overlapping notes with incompatible channel bends were accepted");

    PerformanceTake sharedBend;
    sharedBend.sampleRate = 48000.0;
    PerformanceEvent longer = note;
    longer.pitchCents = 6050.0;
    longer.samplePosition = 1000;
    longer.durationSamples = 48000;
    PerformanceEvent shorter = longer;
    shorter.pitchCents = 6250.0; // Different key, same -50-cent bend.
    shorter.samplePosition = 12000;
    shorter.durationSamples = 12000;
    if (!sharedBend.append(longer) || !sharedBend.append(shorter))
        return fail("could not build shared-bend overlap test");
    if (!MidiExpressionProjector::project(sharedBend, midi, summary, config))
        return fail("overlapping notes with the same bend were rejected");
    bool resetAtShortEnd = false, resetAtLongEnd = false;
    for (const auto& event : midi) {
        if (event.kind == MidiProjectionKind::PitchBend &&
            event.data2 == 8192 && event.samplePosition == 24000)
            resetAtShortEnd = true;
        if (event.kind == MidiProjectionKind::PitchBend &&
            event.data2 == 8192 && event.samplePosition == 49000)
            resetAtLongEnd = true;
    }
    if (resetAtShortEnd || !resetAtLongEnd)
        return fail("shared bend was reset before the final overlapping note ended");

    // A dynamic bend at a moment with two sounding notes would retune
    // both notes on a shared MIDI channel; reject instead of corrupting harmony.
    PerformanceTake dynamicConflict;
    dynamicConflict.sampleRate = 48000.0;
    PerformanceEvent first = note;
    first.pitchCents = 6000.0;
    PerformanceEvent second = first;
    second.pitchCents = 6400.0;
    second.samplePosition = 12000;
    second.durationSamples = 24000;
    PerformanceEvent bendFrame = pitch;
    bendFrame.samplePosition = 18000;
    if (!dynamicConflict.append(first) || !dynamicConflict.append(second) ||
        !dynamicConflict.append(bendFrame))
        return fail("could not build dynamic bend overlap test");
    if (MidiExpressionProjector::project(dynamicConflict, midi, summary, config))
        return fail("dynamic bend affecting multiple active notes was accepted");

    PerformanceTake extremePitchTake;
    extremePitchTake.sampleRate = 48000.0;
    PerformanceEvent extremePitch = note;
    extremePitch.pitchCents = 1.0e300;
    if (!extremePitchTake.append(extremePitch))
        return fail("could not build extreme finite pitch test");
    if (!MidiExpressionProjector::project(extremePitchTake, midi, summary, config) ||
        summary.notes != 0 || !midi.empty())
        return fail("extreme finite pitch was not safely ignored");

    PerformanceTake overflowTake;
    overflowTake.sampleRate = 48000.0;
    PerformanceEvent overflowNote = note;
    overflowNote.samplePosition = std::numeric_limits<std::int64_t>::max() - 10;
    overflowNote.durationSamples = 1000.0;
    if (!overflowTake.append(overflowNote))
        return fail("could not build overflowing note-end test");
    if (MidiExpressionProjector::project(overflowTake, midi, summary, config))
        return fail("note end overflow was accepted");

    MidiProjectionConfig invalid = config;
    invalid.pitchBendRangeSemitones = 0;
    if (MidiExpressionProjector::project(take, midi, summary, invalid))
        return fail("invalid bend range was accepted");

    InstrumentProfile profile;
    profile.id = "test-transposed";
    profile.displayName = "Test Transposed Instrument";
    profile.lowestMidiNote = 60;
    profile.highestMidiNote = 80;
    profile.octaveTranspose = 1;
    profile.midiChannel = 5;
    profile.pitchBendRangeSemitones = 12;
    profile.supportsExpression = false;
    profile.supportsModulation = false;
    profile.articulations.push_back({
        static_cast<std::uint16_t>(ArticulationKind::Vibrato), 74, 96});
    profile.articulations.push_back({
        static_cast<std::uint16_t>(ArticulationKind::Slide), 20, 90});
    take.events.front().articulation = static_cast<std::uint16_t>(ArticulationKind::Slide);
    if (!MidiExpressionProjector::project(take, profile, midi, summary))
        return fail("profile-aware projection rejected valid profile/take");

    if (summary.notes != 1 || summary.pitchBends != 3 ||
        summary.controlChanges != 10) {
        std::cerr << "profile counts: notes=" << summary.notes
                  << " bends=" << summary.pitchBends
                  << " CC=" << summary.controlChanges
                  << " events=" << midi.size() << '\n';
        return fail("unexpected profile projection counts");
    }

    bool profileNote = false;
    bool articulationMapped = false;
    bool articulationReset = false;
    for (const auto& event : midi) {
        if (event.channel != 5) return fail("profile event used wrong MIDI channel");
        if (event.kind == MidiProjectionKind::NoteOn)
            profileNote = event.data1 == 73;
        if (event.kind == MidiProjectionKind::ControlChange && event.data1 == 11)
            return fail("unsupported expression CC was emitted");
        if (event.kind == MidiProjectionKind::ControlChange &&
            event.data1 == 74 && event.data2 == 96)
            articulationMapped = true;
        if (event.kind == MidiProjectionKind::ControlChange &&
            event.data1 == 20 && event.data2 == 90)
            articulationMapped = true;
        if (event.kind == MidiProjectionKind::ControlChange &&
            event.data1 == 20 && event.data2 == 0)
            articulationReset = true;
    }
    if (!profileNote) return fail("octave-transposed note was not mapped to 73");
    if (!articulationMapped || !articulationReset)
        return fail("note articulation route or reset was not emitted");

    // Notes rejected by the selected profile's playable range must not
    // leave pitch bends or receiver RPN setup behind.
    PerformanceTake outOfRangeTake;
    outOfRangeTake.sampleRate = 48000.0;
    PerformanceEvent outOfRangeNote = note;
    outOfRangeNote.pitchCents = 6050.0;
    if (!outOfRangeTake.append(outOfRangeNote))
        return fail("could not build out-of-range profile test");
    InstrumentProfile outOfRangeProfile = profile;
    outOfRangeProfile.lowestMidiNote = 78;
    outOfRangeProfile.highestMidiNote = 80;
    if (!MidiExpressionProjector::project(outOfRangeTake, outOfRangeProfile,
                                           midi, summary) ||
        summary.notes != 0 || summary.pitchBends != 0 || !midi.empty())
        return fail("out-of-range note left orphan MIDI events");

    // A dropped overlapping note must not postpone the surviving note's bend reset.
    InstrumentProfile narrowProfile = profile;
    narrowProfile.octaveTranspose = 0;
    narrowProfile.lowestMidiNote = 60;
    narrowProfile.highestMidiNote = 62;
    PerformanceTake partialRangeTake;
    partialRangeTake.sampleRate = 48000.0;
    PerformanceEvent inRange = note;
    inRange.pitchCents = 6050.0;
    inRange.samplePosition = 1000;
    inRange.durationSamples = 12000;
    PerformanceEvent droppedOverlap = inRange;
    droppedOverlap.pitchCents = 6250.0;
    droppedOverlap.samplePosition = 6000;
    droppedOverlap.durationSamples = 36000;
    if (!partialRangeTake.append(inRange) ||
        !partialRangeTake.append(droppedOverlap))
        return fail("could not build partial-range overlap test");
    if (!MidiExpressionProjector::project(partialRangeTake, narrowProfile,
                                            midi, summary))
        return fail("partial-range overlap projection failed");
    bool survivingReset = false;
    for (const auto& event : midi) {
        if (event.kind == MidiProjectionKind::PitchBend &&
            event.data2 == 8192 && event.samplePosition == 13000)
            survivingReset = true;
    }
    if (summary.notes != 1 || !survivingReset)
        return fail("dropped note incorrectly held the surviving bend");

    InstrumentProfile noBendProfile = profile;
    noBendProfile.supportsPitchBend = false;
    if (MidiExpressionProjector::project(take, noBendProfile, midi, summary))
        return fail("microtonal note was silently rounded for a no-bend instrument");

    PerformanceTake glidingSemitoneTake;
    glidingSemitoneTake.sampleRate = 48000.0;
    PerformanceEvent semitoneNote = note;
    semitoneNote.pitchCents = 6100.0;
    PerformanceEvent glide = pitch;
    glide.pitchCents = 6125.0;
    if (!glidingSemitoneTake.append(semitoneNote) ||
        !glidingSemitoneTake.append(glide))
        return fail("could not build unsupported glide test");
    if (MidiExpressionProjector::project(glidingSemitoneTake, noBendProfile,
                                          midi, summary))
        return fail("dynamic pitch bend was silently discarded for a no-bend instrument");
    std::cout << "MIDI expression projection test passed\n";
    return 0;
}
