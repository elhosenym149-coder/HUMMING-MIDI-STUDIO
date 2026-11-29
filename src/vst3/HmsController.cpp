#include "HmsController.h"
#include "HmsIds.h"

namespace hms::vst3 {

Steinberg::FUnknown* HmsController::createInstance(void*) {
    return static_cast<Steinberg::Vst::IEditController*>(new HmsController());
}

Steinberg::tresult PLUGIN_API HmsController::initialize(Steinberg::FUnknown* context) {
    const auto result = EditController::initialize(context);
    if (result != Steinberg::kResultOk) {
        return result;
    }

    auto* maqam = new Steinberg::Vst::StringListParameter(
        STR16("Maqam"), kMaqamParameter);
    maqam->appendString(STR16("Rast"));
    maqam->appendString(STR16("Bayati"));
    maqam->appendString(STR16("Hijaz"));
    maqam->appendString(STR16("Nahawand"));
    maqam->appendString(STR16("Saba"));
    maqam->appendString(STR16("Sikah"));
    maqam->appendString(STR16("Kurd"));
    maqam->appendString(STR16("Ajam"));
    maqam->setNormalized(0.0);
    parameters.addParameter(maqam);

    auto* tonic = new Steinberg::Vst::StringListParameter(
        STR16("Tonic"), kTonicParameter);
    tonic->appendString(STR16("C"));
    tonic->appendString(STR16("C#"));
    tonic->appendString(STR16("D"));
    tonic->appendString(STR16("D#"));
    tonic->appendString(STR16("E"));
    tonic->appendString(STR16("F"));
    tonic->appendString(STR16("F#"));
    tonic->appendString(STR16("G"));
    tonic->appendString(STR16("G#"));
    tonic->appendString(STR16("A"));
    tonic->appendString(STR16("A#"));
    tonic->appendString(STR16("B"));
    tonic->setNormalized(0.0);
    parameters.addParameter(tonic);

    auto* interpretation = new Steinberg::Vst::StringListParameter(
        STR16("Interpretation"), kInterpretationParameter);
    interpretation->appendString(STR16("Raw"));
    interpretation->appendString(STR16("Expressive"));
    interpretation->appendString(STR16("Strict"));
    interpretation->getInfo().defaultNormalizedValue = 0.5;
    interpretation->setNormalized(0.5);
    parameters.addParameter(interpretation);

    parameters.addParameter(new Steinberg::Vst::RangeParameter(
        STR16("Gate Threshold"), kGateThresholdParameter, STR16("dB"),
        -60.0, -18.0, -42.0));

    parameters.addParameter(new Steinberg::Vst::RangeParameter(
        STR16("Pitch Bend Range"), kPitchBendRangeParameter, STR16("semitones"),
        1.0, 12.0, 2.0, 11));

    parameters.addParameter(new Steinberg::Vst::Parameter(
        STR16("Bypass"), kBypassParameter, nullptr, 0.0,
        Steinberg::Vst::kStepCountBoolean,
        Steinberg::Vst::ParameterInfo::kCanAutomate |
            Steinberg::Vst::ParameterInfo::kIsBypass));

    return Steinberg::kResultOk;
}

} // namespace hms::vst3
