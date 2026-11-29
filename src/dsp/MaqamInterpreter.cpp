#include "dsp/MaqamInterpreter.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace hms::dsp {

double MaqamInterpreter::apply(double frequencyHz, int maqamIndex, int tonic,
                               InterpretationMode mode) noexcept {
    if (mode == InterpretationMode::Raw || !(frequencyHz > 0.0) ||
        !std::isfinite(frequencyHz)) {
        return frequencyHz;
    }

    static constexpr double scales[8][8] = {
        {0.0, 200.0, 350.0, 500.0, 700.0, 900.0, 1050.0, 1200.0}, // Rast
        {0.0, 150.0, 300.0, 500.0, 700.0, 850.0, 1000.0, 1200.0}, // Bayati
        {0.0, 100.0, 400.0, 500.0, 700.0, 800.0, 1100.0, 1200.0}, // Hijaz
        {0.0, 200.0, 300.0, 500.0, 700.0, 800.0, 1000.0, 1200.0}, // Nahawand
        {0.0, 150.0, 300.0, 450.0, 700.0, 800.0, 1000.0, 1200.0}, // Saba
        {0.0, 150.0, 350.0, 500.0, 700.0, 850.0, 1050.0, 1200.0}, // Sikah
        {0.0, 100.0, 300.0, 500.0, 700.0, 800.0, 1000.0, 1200.0}, // Kurd
        {0.0, 200.0, 400.0, 500.0, 700.0, 900.0, 1100.0, 1200.0}  // Ajam
    };

    const double inputMidi = 69.0 + 12.0 * std::log2(frequencyHz / 440.0);
    const double relativeCents = (inputMidi - static_cast<double>(std::clamp(tonic, 0, 11))) * 100.0;
    const int baseOctave = static_cast<int>(std::floor(relativeCents / 1200.0));
    double nearestCents = relativeCents;
    double nearestDistance = std::numeric_limits<double>::max();
    const int safeMaqam = std::clamp(maqamIndex, 0, 7);

    for (int octave = baseOctave - 1; octave <= baseOctave + 1; ++octave) {
        for (double interval : scales[safeMaqam]) {
            const double candidate = static_cast<double>(octave) * 1200.0 + interval;
            const double distance = std::abs(relativeCents - candidate);
            if (distance < nearestDistance) {
                nearestDistance = distance;
                nearestCents = candidate;
            }
        }
    }

    const double targetMidi = static_cast<double>(std::clamp(tonic, 0, 11)) + nearestCents / 100.0;
    const double correction = mode == InterpretationMode::Strict ? 1.0 : 0.35;
    const double correctedMidi = inputMidi + correction * (targetMidi - inputMidi);
    return 440.0 * std::pow(2.0, (correctedMidi - 69.0) / 12.0);
}

} // namespace hms::dsp
