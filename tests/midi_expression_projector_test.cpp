#include "core/MidiExpressionProjector.h"

#include <cmath>
#include <iostream>
#include <vector>

int main() {
    using namespace hms::core;
    PerformanceTake take;
    take.sampleRate = 48000.0;

    PerformanceEvent note{};
    note.kind = EventKind::Note;
    note.samplePosition = 1000;
    note.durationSamples = 48000;
    note.pitchCents = 6050.0; // C#4 plus a quarter-tone offset.
    note.velocity = 101;
    note.confidence = 0.95;
    if (!take.append(note)) return 1;

    PerformanceEvent pitch{};
    pitch.kind = EventKind::Pitch;
    pitch.samplePosition = 24000;
    pitch.pitchCents = 6075.0;
    pitch.confidence = 0.9;
    if (!take.append(pitch)) return 1;

    PerformanceEvent dynamics{};
    dynamics.kind = EventKind::Dynamics;
    dynamics.samplePosition = 12000;
    dynamics.value = 0.7;
    dynamics.confidence = 0.9;
    if (!take.append(dynamics)) return 1;

    PerformanceEvent vibrato{};
    vibrato.kind = EventKind::Articulation;
    vibrato.samplePosition = 30000;
    vibrato.durationSamples = 6000;
    vibrato.value = 35.0;
    vibrato.articulation = static_cast<std::uint16_t>(ArticulationKind::Vibrato);
    vibrato.confidence = 0.8;
    if (!take.append(vibrato)) return 1;

    std::vector<MidiProjectionEvent> midi;
    MidiProjectionSummary summary{};
    MidiProjectionConfig config{};
    config.channel = 2;
    config.pitchBendRangeSemitones = 2;
    if (!MidiExpressionProjector::project(take, midi, summary, config)) return 1;

    if (summary.notes != 1 || summary.pitchBends != 1 ||
        summary.controlChanges != 3 || midi.size() != 6) {
        std::cerr << "Unexpected MIDI projection counts\n";
        return 1;
    }
    if (midi.front().kind != MidiProjectionKind::NoteOn ||
        midi.front().data1 != 61 || midi.front().channel != 2 ||
        midi.front().data2 != 101) {
        std::cerr << "Incorrect note-on projection\n";
        return 1;
    }
    bool foundBend = false, foundExpression = false, foundVibrato = false;
    for (const auto& event : midi) {
        if (event.kind == MidiProjectionKind::PitchBend) {
            foundBend = true;
            if (event.data2 == 8192) return 1;
        }
        if (event.kind == MidiProjectionKind::ControlChange && event.data1 == 11)
            foundExpression = event.data2 == 89;
        if (event.kind == MidiProjectionKind::ControlChange && event.data1 == 1)
            foundVibrato = event.data2 > 0;
    }
    if (!foundBend || !foundExpression || !foundVibrato) return 1;

    MidiProjectionConfig invalid = config;
    invalid.pitchBendRangeSemitones = 0;
    if (MidiExpressionProjector::project(take, midi, summary, invalid)) return 1;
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
    profile.articulations.push_back({static_cast<std::uint16_t>(ArticulationKind::Vibrato), 74, 96});
    if (!MidiExpressionProjector::project(take, profile, midi, summary)) return 1;
    if (summary.notes != 1 || summary.pitchBends != 1 ||
        summary.controlChanges != 2) return 1;
    bool profileNote = false;
    for (const auto& event : midi) {
        if (event.channel != 5) return 1;
        if (event.kind == MidiProjectionKind::NoteOn) {
            profileNote = event.data1 == 73;
        }
        if (event.kind == MidiProjectionKind::ControlChange && event.data1 == 11)
            return 1;
    }
    bool articulationMapped = false;
    for (const auto& event : midi)
        if (event.kind == MidiProjectionKind::ControlChange && event.data1 == 74 && event.data2 == 96)
            articulationMapped = true;
    if (!profileNote || !articulationMapped || summary.controlChanges != 2) return 1;

    std::cout << "MIDI expression projection test passed\n";
    return 0;
}
