#pragma once

#include "core/InstrumentProfile.h"
#include "core/PerformanceEventModel.h"

#include <cstdint>
#include <string>
#include <vector>
#include <utility>

namespace hms::core {

// Built-in MIDI destination profiles. These describe practical MIDI ranges and
// controller conventions; they do not claim to load or configure a sound library.
class InstrumentProfileCatalog {
public:
    static std::vector<InstrumentProfile> builtIn() {
        std::vector<InstrumentProfile> result;
        result.reserve(9);
        result.push_back(make("piano", "Piano", 21, 108, false, false,
                              {{static_cast<std::uint16_t>(ArticulationKind::Staccato), CC_ARTICULATION, 32}}));
        result.push_back(make("guitar", "Guitar", 40, 88, true, true,
                              {{static_cast<std::uint16_t>(ArticulationKind::Slide),  CC_ARTICULATION, 80},
                               {static_cast<std::uint16_t>(ArticulationKind::Legato), CC_ARTICULATION, 48}}));
        result.push_back(make("bass", "Electric Bass", 28, 67, true, true, {}));
        result.push_back(make("violin", "Violin", 55, 103, true, true,
                              {{static_cast<std::uint16_t>(ArticulationKind::Tremolo), CC_ARTICULATION, 64},
                               {static_cast<std::uint16_t>(ArticulationKind::Legato),  CC_ARTICULATION, 48}}));
        result.push_back(make("flute", "Flute", 60, 96, true, true,
                              {{static_cast<std::uint16_t>(ArticulationKind::Trill), CC_ARTICULATION, 96}}));
        result.push_back(make("oud", "Oud", 40, 84, true, true,
                              {{static_cast<std::uint16_t>(ArticulationKind::Slide), CC_ARTICULATION, 80},
                               {static_cast<std::uint16_t>(ArticulationKind::Tremolo), CC_ARTICULATION, 64}}));
        result.push_back(make("qanun", "Qanun", 45, 96, true, true,
                              {{static_cast<std::uint16_t>(ArticulationKind::Trill), CC_ARTICULATION, 96}}));
        result.push_back(make("ney", "Ney", 60, 96, true, true,
                              {{static_cast<std::uint16_t>(ArticulationKind::Vibrato), CC_ARTICULATION, 72},
                               {static_cast<std::uint16_t>(ArticulationKind::Glide), CC_ARTICULATION, 80}}));
        result.push_back(make("darbuka", "Darbuka", 35, 81, false, false, {}));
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

    static InstrumentProfile make(const char* id, const char* name, int low, int high,
                                  bool pitchBend, bool modulation,
                                  std::vector<ArticulationRoute> routes) {
        InstrumentProfile p;
        p.id = id; p.displayName = name;
        p.lowestMidiNote = low; p.highestMidiNote = high;
        p.pitchBendRangeSemitones = 2;
        p.supportsPitchBend = pitchBend;
        p.supportsModulation = modulation;
        p.articulations = std::move(routes);
        return p;
    }
};

} // namespace hms::core
