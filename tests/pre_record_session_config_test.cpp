#include "core/PreRecordSessionConfig.h"

#include <cassert>

using namespace hms::core;

static InstrumentProfile instrument(const char* id, unsigned channel) {
    InstrumentProfile p;
    p.id = id;
    p.displayName = id;
    p.lowestMidiNote = 36;
    p.highestMidiNote = 96;
    p.midiChannel = static_cast<std::uint8_t>(channel);
    return p;
}

int main() {
    PreRecordSessionConfig config;
    config.instruments = {instrument("oud", 0)};
    config.tempoBpm = 112.0;
    config.quantize.tempoBpm = 112.0;
    config.maqamIndex = 1; // Bayati.
    config.tonic = 2; // D.
    config.captureSource = CaptureSource::DawAudioTrack;
    config.performanceSource = PerformanceSource::Singing;
    assert(config.isValid());

    // Triplet subdivisions are first-class session quantize choices.
    config.quantize.gridDenominator = 12; // Eighth-note triplets.
    assert(config.isValid());
    config.quantize.gridDenominator = 24; // Sixteenth-note triplets.
    assert(config.isValid());
    config.quantize.gridDenominator = 16;

    config.destinationMode = DestinationMode::MultiInstrument;
    config.instruments.push_back(instrument("qanun", 1));
    assert(config.isValid());

    config.destinationMode = DestinationMode::LibrarySet;
    config.librarySetName = "Arabic Ensemble";
    assert(config.isValid());

    config.librarySetName.clear();
    assert(!config.isValid());

    config.destinationMode = DestinationMode::MultiInstrument;
    config.librarySetName = "unused";
    config.instruments[1].midiChannel = 0;
    assert(!config.isValid()); // Distinct output lanes need distinct channels.

    config.instruments[1].midiChannel = 1;
    config.quantize.tempoBpm = 120.0;
    assert(!config.isValid()); // Session and quantizer tempo must agree.

    config.quantize.tempoBpm = config.tempoBpm;
    config.instruments = {instrument("oud", 0)};
    config.destinationMode = DestinationMode::SoloInstrument;
    assert(config.isValid());
    return 0;
}
