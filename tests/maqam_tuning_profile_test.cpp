#include "dsp/MaqamInterpreter.h"

#include <array>
#include <cmath>
#include <iostream>

namespace {
bool near(double a, double b, double tolerance = 0.001) {
    return std::abs(a - b) <= tolerance;
}
}

int main() {
    hms::dsp::MaqamTuning custom;
    custom.name = "Custom Rast variant";
    custom.degreeCount = 7;
    custom.degreeCents = {{0.0, 200.0, 340.0, 500.0, 700.0, 900.0, 1050.0}};
    if (!custom.isValid()) return 1;

    // A user-defined 340-cent degree must be preserved exactly at full strength.
    const double tonic = 6200.0;
    const double quarterToneVariant = tonic + 340.0;
    const double strict = hms::dsp::MaqamInterpreter::applyCents(
        quarterToneVariant, tonic, custom, 1.0);
    if (!near(strict, quarterToneVariant)) {
        std::cerr << "Custom tuning degree was not preserved\n";
        return 2;
    }

    // Expressive correction moves toward a degree but retains part of the contour.
    const double raw = tonic + 375.0;
    const double expressive = hms::dsp::MaqamInterpreter::applyCents(
        raw, tonic, custom, 0.35);
    if (!(expressive < raw && expressive > quarterToneVariant)) {
        std::cerr << "Partial correction did not preserve the input contour\n";
        return 3;
    }

    const double unchanged = hms::dsp::MaqamInterpreter::applyCents(
        raw, tonic, custom, 0.0);
    if (!near(unchanged, raw)) return 4;

    custom.degreeCents[2] = custom.degreeCents[1];
    if (custom.isValid()) {
        std::cerr << "Invalid duplicate tuning degrees were accepted\n";
        return 5;
    }

    std::cout << "Custom maqam tuning tests passed\n";
    return 0;
}
