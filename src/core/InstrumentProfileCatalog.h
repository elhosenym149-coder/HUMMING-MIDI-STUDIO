#pragma once

#include "core/InstrumentProfile.h"
#include "core/PerformanceEventModel.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace hms::core {

// Generic destination profiles aligned with the Target Instrument menu.
// Ranges and controller capabilities are conservative MIDI defaults; these
// profiles do not load sounds, infer a library's keyswitches, or configure Kontakt.
class InstrumentProfileCatalog {
public:
    static std::vector<InstrumentProfile> builtIn() {
        std::vector<InstrumentProfile> result;
        result.reserve(42);

        // Menu indices 2..4: guitars
        result.push_back(make("guitar", "Acoustic Guitar", 40, 88, true, true,
            {{art(ArticulationKind::Slide, 80), art(ArticulationKind::Legato, 48)}}));
        result.push_back(make("electric-guitar", "Electric Guitar", 40, 88, true, true,
            {{art(ArticulationKind::Slide, 80), art(ArticulationKind::Legato, 48)}}));
        result.push_back(make("classical-guitar", "Classical Guitar", 40, 88, true, false,
            {{art(ArticulationKind::Slide, 80)}}));

        // Menu indices 5..7: bass family
        result.push_back(make("bass", "Bass Guitar", 28, 67, true, true, {}));
        result.push_back(make("acoustic-bass", "Acoustic Bass", 28, 67, true, false, {}));
        result.push_back(make("synth-bass", "Synth Bass", 24, 72, true, true, {}));

        // Menu indices 8..11: keyboard family
        result.push_back(make("piano", "Piano", 21, 108, false, false,
            {{art(ArticulationKind::Staccato, 32)}}));
        result.push_back(make("electric-piano", "Electric Piano", 28, 96, true, true, {}));
        result.push_back(make("organ", "Organ", 36, 96, false, false, {}));
        result.push_back(make("synthesizer", "Synthesizer", 0, 127, true, true, {}));

        // Menu indices 12..16: strings
        result.push_back(make("violin", "Violin", 55, 103, true, true,
            {{art(ArticulationKind::Tremolo, 64), art(ArticulationKind::Legato, 48)}}));
        result.push_back(make("viola", "Viola", 48, 88, true, true,
            {{art(ArticulationKind::Tremolo, 64)}}));
        result.push_back(make("cello", "Cello", 36, 76, true, true,
            {{art(ArticulationKind::Tremolo, 64), art(ArticulationKind::Legato, 48)}}));
        result.push_back(make("double-bass", "Double Bass", 28, 67, true, true, {}));
        result.push_back(make("string-section", "String Section", 36, 103, true, true,
            {{art(ArticulationKind::Tremolo, 64)}}));

        // Menu indices 17..25: orchestral winds and brass
        result.push_back(make("flute", "Flute", 60, 96, true, true,
            {{art(ArticulationKind::Trill, 96)}}));
        result.push_back(make("clarinet", "Clarinet", 50, 94, true, true,
            {{art(ArticulationKind::Trill, 96)}}));
        result.push_back(make("oboe", "Oboe", 58, 91, true, true, {}));
        result.push_back(make("bassoon", "Bassoon", 34, 75, true, true, {}));
        result.push_back(make("saxophone", "Saxophone", 49, 80, true, true, {}));
        result.push_back(make("trumpet", "Trumpet", 54, 82, true, true, {}));
        result.push_back(make("trombone", "Trombone", 40, 76, true, true, {}));
        result.push_back(make("french-horn", "French Horn", 34, 77, true, true, {}));
        result.push_back(make("tuba", "Tuba", 28, 58, true, true, {}));

        // Menu indices 26..35: plucked and Arabic instruments
        result.push_back(make("oud", "Oud", 40, 84, true, true,
            {{art(ArticulationKind::Slide, 80), art(ArticulationKind::Tremolo, 64)}}));
        result.push_back(make("qanun", "Qanun", 45, 96, true, true,
            {{art(ArticulationKind::Trill, 96)}}));
        result.push_back(make("ney", "Ney", 60, 96, true, true,
            {{art(ArticulationKind::Vibrato, 72), art(ArticulationKind::Glide, 80)}}));
        result.push_back(make("kawala", "Nay / Kawala", 55, 90, true, true,
            {{art(ArticulationKind::Vibrato, 72), art(ArticulationKind::Glide, 80)}}));
        result.push_back(make("buzuq", "Buzuq", 40, 84, true, true,
            {{art(ArticulationKind::Slide, 80)}}));
        result.push_back(make("saz", "Saz / Baglama", 40, 84, true, true,
            {{art(ArticulationKind::Slide, 80)}}));
        result.push_back(make("sitar", "Sitar", 38, 88, true, true,
            {{art(ArticulationKind::Slide, 80), art(ArticulationKind::Tremolo, 64)}}));
        result.push_back(make("harp", "Harp", 24, 103, false, false, {}));
        result.push_back(make("mandolin", "Mandolin", 55, 88, true, false, {}));
        result.push_back(make("banjo", "Banjo", 45, 88, true, false, {}));

        // Menu indices 36..41: percussion
        result.push_back(make("drum-kit", "Drum Kit", 35, 81, false, false, {}));
        result.push_back(make("darbuka", "Darbuka", 35, 81, false, false, {}));
        result.push_back(make("tabla", "Tabla", 35, 81, false, false, {}));
        result.push_back(make("riq", "Riq", 35, 81, false, false, {}));
        result.push_back(make("frame-drum", "Frame Drum", 35, 81, false, false, {}));
        result.push_back(make("hand-percussion", "Hand Percussion", 35, 81, false, false, {}));

        // Menu indices 42..43: generic accompaniment/custom destinations
        result.push_back(make("chord-accompaniment", "Chord Accompaniment", 21, 108, false, false, {}));
        result.push_back(make("custom", "Custom Instrument Profile", 0, 127, true, true, {}));

        return result;
    }

    static bool find(const std::string& id, InstrumentProfile& output) {
        const auto profiles = builtIn();
        for (const auto& profile : profiles) {
            if (profile.id == id) { output = profile; return true; }
        }
        return false;
    }

private:
    static constexpr std::uint8_t CC_ARTICULATION = 20;

    static ArticulationRoute art(ArticulationKind kind, std::uint8_t value) {
        return {static_cast<std::uint16_t>(kind), CC_ARTICULATION, value};
    }

    static InstrumentProfile make(const char* id, const char* name, int low, int high,
                                  bool pitchBend, bool modulation,
                                  std::vector<ArticulationRoute> routes) {
        InstrumentProfile p;
        p.id = id;
        p.displayName = name;
        p.lowestMidiNote = low;
        p.highestMidiNote = high;
        p.pitchBendRangeSemitones = 2;
        p.supportsPitchBend = pitchBend;
        p.supportsModulation = modulation;
        p.supportsExpression = pitchBend || modulation;
        p.articulations = std::move(routes);
        return p;
    }
};

} // namespace hms::core
