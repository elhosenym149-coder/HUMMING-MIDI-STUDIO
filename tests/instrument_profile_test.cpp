#include "core/InstrumentProfile.h"

#include <iostream>

int main() {
    using namespace hms::core;
    InstrumentProfile bass;
    bass.id = "electric-bass";
    bass.displayName = "Electric Bass";
    bass.lowestMidiNote = 28;
    bass.highestMidiNote = 67;
    bass.octaveTranspose = 0;
    bass.midiChannel = 1;
    bass.pitchBendRangeSemitones = 2;
    bass.articulations = {{1, 1, 72}, {2, 11, 90}};

    if (!bass.isValid()) return 1;
    int target = -1;
    if (!bass.mapNote(40, target) || target != 40) return 1;
    if (bass.mapNote(80, target)) return 1;
    if (bass.routeArticulation(1) == nullptr ||
        bass.routeArticulation(1)->controller != 1) return 1;

    bass.octaveTranspose = 1;
    if (bass.mapNote(60, target) || !bass.mapNote(48, target) || target != 60) {
        // 48 transposes to 60 and is valid; 60 transposes outside the range.
        return 1;
    }
    bass.articulations.push_back({1, 2, 10});
    if (bass.isValid()) return 1;
    std::cout << "Instrument profile test passed\n";
    return 0;
}
