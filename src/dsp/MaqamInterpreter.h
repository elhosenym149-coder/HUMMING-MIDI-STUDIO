#pragma once

namespace hms::dsp {

enum class InterpretationMode : int {
    Raw = 0,
    Expressive = 1,
    Strict = 2
};

class MaqamInterpreter {
public:
    // maqamIndex: Rast, Bayati, Hijaz, Nahawand, Saba, Sikah, Kurd, Ajam.
    // tonic: MIDI pitch class 0..11 (C..B).
    static double apply(double frequencyHz, int maqamIndex, int tonic,
                        InterpretationMode mode) noexcept;
};

} // namespace hms::dsp
