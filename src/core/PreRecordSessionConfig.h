#pragma once

#include "core/InstrumentProfile.h"
#include "core/PerformanceQuantizer.h"

#include <cmath>
#include <cstdint>
#include <string>
#include <unordered_set>
#include <vector>

namespace hms::core {

enum class CaptureSource : std::uint8_t {
    DirectMicrophone = 0, DawAudioTrack = 1, ImportedAudio = 2
};
enum class PerformanceSource : std::uint8_t {
    Humming = 0, Singing = 1, InstrumentSolo = 2, Percussion = 3, RecordedAudio = 4
};
enum class DestinationMode : std::uint8_t {
    SoloInstrument = 0, MultiInstrument = 1, LibrarySet = 2
};
enum class PitchCorrectionMode : std::uint8_t {
    Raw = 0, Expressive = 1, Strict = 2
};

struct PreRecordSessionConfig {
    double tempoBpm{120.0};
    bool syncToHostTempo{false};
    std::uint8_t meterNumerator{4};
    std::uint8_t meterDenominator{4};
    std::uint8_t countInBars{1};
    int maqamIndex{0};
    int tonic{0};
    PitchCorrectionMode correctionMode{PitchCorrectionMode::Expressive};
    double correctionStrength{0.35};
    CaptureSource captureSource{CaptureSource::DawAudioTrack};
    PerformanceSource performanceSource{PerformanceSource::Singing};
    DestinationMode destinationMode{DestinationMode::SoloInstrument};
    std::string librarySetName;
    std::vector<InstrumentProfile> instruments;
    PerformanceQuantizeOptions quantize{};

    [[nodiscard]] bool isValid() const {
        if (!std::isfinite(tempoBpm) || tempoBpm < 20.0 || tempoBpm > 300.0 ||
            meterNumerator < 1 || meterNumerator > 32 ||
            !(meterDenominator == 1 || meterDenominator == 2 ||
              meterDenominator == 4 || meterDenominator == 8 ||
              meterDenominator == 16) ||
            countInBars > 8 || maqamIndex < 0 || maqamIndex > 7 ||
            tonic < 0 || tonic > 11 ||
            static_cast<unsigned>(correctionMode) > 2 ||
            !std::isfinite(correctionStrength) || correctionStrength < 0.0 ||
            correctionStrength > 1.0 ||
            static_cast<unsigned>(captureSource) > 2 ||
            static_cast<unsigned>(performanceSource) > 4 ||
            static_cast<unsigned>(destinationMode) > 2 ||
            !std::isfinite(quantize.strength) || quantize.strength < 0.0 ||
            quantize.strength > 1.0 ||
            !(quantize.gridDenominator == 4 || quantize.gridDenominator == 8 ||
              quantize.gridDenominator == 12 || quantize.gridDenominator == 16 ||
              quantize.gridDenominator == 24 || quantize.gridDenominator == 32) ||
            !std::isfinite(quantize.toleranceGridFraction) ||
            quantize.toleranceGridFraction < 0.0 || quantize.toleranceGridFraction > 0.5 ||
            !std::isfinite(quantize.swing) || quantize.swing < 0.0 || quantize.swing > 0.33 ||
            !std::isfinite(quantize.minimumConfidence) ||
            quantize.minimumConfidence < 0.0 || quantize.minimumConfidence > 1.0 ||
            !std::isfinite(quantize.graceNoteMinimumGridFraction) ||
            quantize.graceNoteMinimumGridFraction < 0.0 ||
            quantize.graceNoteMinimumGridFraction > 1.0 ||
            !std::isfinite(quantize.tempoBpm) ||
            std::abs(quantize.tempoBpm - tempoBpm) > 1.0e-6 ||
            instruments.empty())
            return false;

        if (destinationMode == DestinationMode::SoloInstrument && instruments.size() != 1)
            return false;
        if (destinationMode != DestinationMode::SoloInstrument && instruments.size() < 2)
            return false;
        if (destinationMode == DestinationMode::LibrarySet && librarySetName.empty())
            return false;

        std::unordered_set<std::string> ids;
        std::unordered_set<unsigned> channels;
        for (const auto& instrument : instruments) {
            if (!instrument.isValid() || !ids.insert(instrument.id).second ||
                !channels.insert(instrument.midiChannel).second)
                return false;
        }
        return true;
    }
};

} // namespace hms::core
