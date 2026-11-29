#include "dsp/MaqamInterpreter.h"

#include <array>
#include <cmath>
#include <iostream>

namespace {
constexpr double kCentsTolerance = 0.05;

double midiToFrequency(double midi) {
    return 440.0 * std::pow(2.0, (midi - 69.0) / 12.0);
}

double centsBetween(double a, double b) {
    return 1200.0 * std::log2(a / b);
}

bool nearCents(double actual, double expected, double tolerance = kCentsTolerance) {
    return std::abs(centsBetween(actual, expected)) <= tolerance;
}
} // namespace

int main() {
    constexpr std::array<std::array<double, 8>, 8> scales{{
        {{0, 200, 350, 500, 700, 900, 1050, 1200}},
        {{0, 150, 300, 500, 700, 850, 1000, 1200}},
        {{0, 100, 400, 500, 700, 800, 1100, 1200}},
        {{0, 200, 300, 500, 700, 800, 1000, 1200}},
        {{0, 150, 300, 450, 700, 800, 1000, 1200}},
        {{0, 150, 350, 500, 700, 850, 1050, 1200}},
        {{0, 100, 300, 500, 700, 800, 1000, 1200}},
        {{0, 200, 400, 500, 700, 900, 1100, 1200}}
    }};

    constexpr int tonic = 2; // D
    for (int maqam = 0; maqam < 8; ++maqam) {
        for (double interval : scales[maqam]) {
            const double expected = midiToFrequency(static_cast<double>(tonic) + interval / 100.0);
            const double actual = hms::dsp::MaqamInterpreter::apply(
                expected, maqam, tonic, hms::dsp::InterpretationMode::Strict);
            if (!nearCents(actual, expected)) {
                std::cerr << "Strict mode altered an in-scale note in maqam " << maqam << "\n";
                return 1;
            }
        }
    }

    const double rawInput = midiToFrequency(tonic + 1.75);
    const double rawOutput = hms::dsp::MaqamInterpreter::apply(
        rawInput, 0, tonic, hms::dsp::InterpretationMode::Raw);
    if (!nearCents(rawOutput, rawInput)) {
        std::cerr << "Raw mode changed the input pitch\n";
        return 1;
    }

    // Bayati's 150-cent degree must remain a genuine quarter-tone pitch.
    const double bayatiQuarterTone = midiToFrequency(tonic + 1.5);
    const double bayatiOutput = hms::dsp::MaqamInterpreter::apply(
        bayatiQuarterTone, 1, tonic, hms::dsp::InterpretationMode::Strict);
    if (!nearCents(bayatiOutput, bayatiQuarterTone)) {
        std::cerr << "Bayati quarter-tone was not preserved\n";
        return 1;
    }

    // Expressive mode should pull toward a nearby scale degree without fully snapping.
    const double offScale = midiToFrequency(tonic + 1.75);
    const double expressive = hms::dsp::MaqamInterpreter::apply(
        offScale, 1, tonic, hms::dsp::InterpretationMode::Expressive);
    const double strict = hms::dsp::MaqamInterpreter::apply(
        offScale, 1, tonic, hms::dsp::InterpretationMode::Strict);
    if (!(std::abs(centsBetween(expressive, strict)) > 0.1 &&
          std::abs(centsBetween(expressive, offScale)) > 0.1)) {
        std::cerr << "Expressive mode did not apply a partial scale correction\n";
        return 1;
    }

    std::cout << "Maqam interpreter synthetic tests passed\n";
    return 0;
}
