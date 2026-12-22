#include "dsp/MaqamInterpreter.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace hms::dsp {

bool MaqamTuning::isValid() const noexcept {
    if (degreeCount < 2 || degreeCount > degreeCents.size() ||
        !std::isfinite(referenceA4Hz) || referenceA4Hz <= 0.0) return false;
    if (std::abs(degreeCents[0]) > 0.001) return false;
    double previous = -1.0;
    for (std::size_t i = 0; i < degreeCount; ++i) {
        const double value = degreeCents[i];
        if (!std::isfinite(value) || value < 0.0 || value >= 1200.0 ||
            value <= previous) return false;
        previous = value;
    }
    return true;
}

double MaqamInterpreter::applyCents(double inputCents, double tonicCents,
                                    const MaqamTuning& tuning,
                                    double correctionStrength) noexcept {
    if (!std::isfinite(inputCents) || !std::isfinite(tonicCents) ||
        !tuning.isValid() || !std::isfinite(correctionStrength)) return inputCents;
    const double strength = std::clamp(correctionStrength, 0.0, 1.0);
    if (strength == 0.0) return inputCents;

    const double relative = inputCents - tonicCents;
    const int octave = static_cast<int>(std::floor(relative / 1200.0));
    double nearest = relative;
    double distance = std::numeric_limits<double>::max();
    for (int candidateOctave = octave - 1; candidateOctave <= octave + 1;
         ++candidateOctave) {
        for (std::size_t i = 0; i < tuning.degreeCount; ++i) {
            const double candidate = static_cast<double>(candidateOctave) * 1200.0 +
                                     tuning.degreeCents[i];
            const double candidateDistance = std::abs(relative - candidate);
            if (candidateDistance < distance) {
                distance = candidateDistance;
                nearest = candidate;
            }
        }
    }
    return inputCents + strength * ((tonicCents + nearest) - inputCents);
}

double MaqamInterpreter::apply(double frequencyHz, int maqamIndex, int tonic,
                               InterpretationMode mode) noexcept {
    if (mode == InterpretationMode::Raw || !(frequencyHz > 0.0) ||
        !std::isfinite(frequencyHz)) return frequencyHz;

    static constexpr double scales[8][8] = {
        {0.0, 200.0, 350.0, 500.0, 700.0, 900.0, 1050.0, 1200.0},
        {0.0, 150.0, 300.0, 500.0, 700.0, 850.0, 1000.0, 1200.0},
        {0.0, 100.0, 400.0, 500.0, 700.0, 800.0, 1100.0, 1200.0},
        {0.0, 200.0, 300.0, 500.0, 700.0, 800.0, 1000.0, 1200.0},
        {0.0, 150.0, 300.0, 450.0, 700.0, 800.0, 1000.0, 1200.0},
        {0.0, 150.0, 350.0, 500.0, 700.0, 850.0, 1050.0, 1200.0},
        {0.0, 100.0, 300.0, 500.0, 700.0, 800.0, 1000.0, 1200.0},
        {0.0, 200.0, 400.0, 500.0, 700.0, 900.0, 1100.0, 1200.0}
    };

    MaqamTuning tuning;
    const int safeMaqam = std::clamp(maqamIndex, 0, 7);
    tuning.degreeCount = 7;
    tuning.name = "Built-in";
    for (std::size_t i = 0; i < tuning.degreeCount; ++i)
        tuning.degreeCents[i] = scales[safeMaqam][i];

    const double inputCents = 6900.0 + 1200.0 * std::log2(frequencyHz / 440.0);
    const double tonicCents = static_cast<double>(std::clamp(tonic, 0, 11)) * 100.0;
    const double strength = mode == InterpretationMode::Strict ? 1.0 : 0.35;
    const double outputCents = applyCents(inputCents, tonicCents, tuning, strength);
    return 440.0 * std::pow(2.0, (outputCents - 6900.0) / 1200.0);
}

} // namespace hms::dsp
