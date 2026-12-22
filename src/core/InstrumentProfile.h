#pragma once

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

namespace hms::core {

struct ArticulationRoute {
    std::uint16_t articulation{0};
    std::uint8_t controller{0};
    std::uint8_t value{0};
};

struct InstrumentProfile {
    std::string id;
    std::string displayName;
    int lowestMidiNote{0};
    int highestMidiNote{127};
    int octaveTranspose{0};
    std::uint8_t midiChannel{0};
    std::uint8_t pitchBendRangeSemitones{2};
    std::uint8_t expressionController{11};
    std::uint8_t modulationController{1};
    bool supportsPitchBend{true};
    bool supportsExpression{true};
    bool supportsModulation{true};
    std::vector<ArticulationRoute> articulations;

    [[nodiscard]] bool isValid() const noexcept {
        if (id.empty() || displayName.empty() || lowestMidiNote < 0 ||
            highestMidiNote > 127 || lowestMidiNote > highestMidiNote ||
            octaveTranspose < -4 || octaveTranspose > 4 || midiChannel > 15 ||
            pitchBendRangeSemitones < 1 || pitchBendRangeSemitones > 24 ||
            expressionController > 127 || modulationController > 127)
            return false;
        for (std::size_t i = 0; i < articulations.size(); ++i) {
            if (articulations[i].controller > 127 || articulations[i].value > 127)
                return false;
            for (std::size_t j = i + 1; j < articulations.size(); ++j)
                if (articulations[i].articulation == articulations[j].articulation)
                    return false;
        }
        return true;
    }

    // Returns false rather than silently clamping a note outside the instrument range.
    [[nodiscard]] bool mapNote(int sourceMidiNote, int& targetMidiNote) const noexcept {
        if (!isValid() || sourceMidiNote < 0 || sourceMidiNote > 127) return false;
        const int mapped = sourceMidiNote + octaveTranspose * 12;
        if (mapped < lowestMidiNote || mapped > highestMidiNote) return false;
        targetMidiNote = mapped;
        return true;
    }

    [[nodiscard]] const ArticulationRoute* routeArticulation(
        std::uint16_t articulation) const noexcept {
        const auto it = std::find_if(articulations.begin(), articulations.end(),
            [articulation](const ArticulationRoute& route) {
                return route.articulation == articulation;
            });
        return it == articulations.end() ? nullptr : &(*it);
    }
};

} // namespace hms::core
