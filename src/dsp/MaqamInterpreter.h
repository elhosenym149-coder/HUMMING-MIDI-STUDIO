#pragma once

#include <array>
#include <cstddef>

namespace hms::dsp {

enum class InterpretationMode : int {
    Raw = 0,
    Expressive = 1,
    Strict = 2
};

// Degree offsets are cents above the tonic, in ascending order.
// Profiles are data, so user/curated tunings need not be hard-coded in the engine.
struct MaqamTuning {
    std::array<double, 16> degreeCents{};
    std::size_t degreeCount{0};
    double referenceA4Hz{440.0};
    const char* name{"Custom"};

    [[nodiscard]] bool isValid() const noexcept;
};

class MaqamInterpreter {
public:
    // maqamIndex: Rast, Bayati, Hijaz, Nahawand, Saba, Sikah, Kurd, Ajam.
    // tonic: MIDI pitch class 0..11 (C..B).
    static double apply(double frequencyHz, int maqamIndex, int tonic,
                        InterpretationMode mode) noexcept;

    // Continuous cents API. Input and output are absolute MIDI cents
    // (MIDI note 69 == 6900 cents). correctionStrength is clamped to [0,1].
    // The original contour can be retained with a strength below 1.
    static double applyCents(double inputCents, double tonicCents,
                             const MaqamTuning& tuning,
                             double correctionStrength) noexcept;
};

} // namespace hms::dsp
