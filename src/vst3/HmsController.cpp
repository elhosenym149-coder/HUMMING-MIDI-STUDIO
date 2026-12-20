#include "HmsController.h"
#include "HmsIds.h"
#include "pluginterfaces/base/ibstream.h"

#if defined(HMS_ENABLE_VSTGUI)
#include "vstgui/plugin-bindings/vst3editor.h"
#include <cstring>
#endif

#include <algorithm>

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

    auto* bypass = new Steinberg::Vst::StringListParameter(
        STR16("Bypass"), kBypassParameter);
    bypass->appendString(STR16("Off"));
    bypass->appendString(STR16("On"));
    bypass->getInfo().flags |= Steinberg::Vst::ParameterInfo::kIsBypass;
    bypass->setNormalized(0.0);
    parameters.addParameter(bypass);

    auto* midiChannel = new Steinberg::Vst::StringListParameter(
        STR16("MIDI Channel"), kMidiChannelParameter);
    midiChannel->appendString(STR16("1"));
    midiChannel->appendString(STR16("2"));
    midiChannel->appendString(STR16("3"));
    midiChannel->appendString(STR16("4"));
    midiChannel->appendString(STR16("5"));
    midiChannel->appendString(STR16("6"));
    midiChannel->appendString(STR16("7"));
    midiChannel->appendString(STR16("8"));
    midiChannel->appendString(STR16("9"));
    midiChannel->appendString(STR16("10"));
    midiChannel->appendString(STR16("11"));
    midiChannel->appendString(STR16("12"));
    midiChannel->appendString(STR16("13"));
    midiChannel->appendString(STR16("14"));
    midiChannel->appendString(STR16("15"));
    midiChannel->appendString(STR16("16"));
    midiChannel->setNormalized(0.0);
    parameters.addParameter(midiChannel);

    parameters.addParameter(new Steinberg::Vst::RangeParameter(
        STR16("MIDI Velocity"), kMidiVelocityParameter, STR16(""),
        1.0, 127.0, 80.0, 126));

    parameters.addParameter(new Steinberg::Vst::RangeParameter(
        STR16("Note Stability"), kNoteStabilityParameter, STR16("frames"),
        1.0, 5.0, 2.0, 4));


    auto* inputMode = new Steinberg::Vst::StringListParameter(
        STR16("Performance Input"), kInputModeParameter);
    inputMode->appendString(STR16("🔎 Auto-detect"));
    inputMode->appendString(STR16("🎵 Humming"));
    inputMode->appendString(STR16("🎤 Singing"));
    inputMode->appendString(STR16("🎸 Instrument imitation"));
    inputMode->appendString(STR16("🥁 Beatboxing / percussion"));
    inputMode->appendString(STR16("🎙 Recorded instrument (experimental)"));
    inputMode->setNormalized(0.0);
    parameters.addParameter(inputMode);

    auto* targetInstrument = new Steinberg::Vst::StringListParameter(
        STR16("Target Instrument"), kTargetInstrumentParameter);
    const char16* instrumentChoices[] = {
        STR16("🔎 Auto / infer role"), STR16("🎤 Lead voice"),
        STR16("🎸 Acoustic guitar"), STR16("🎸 Electric guitar"),
        STR16("🎸 Classical / nylon guitar"), STR16("🎸 Bass guitar"),
        STR16("🎸 Acoustic bass"), STR16("🎛 Synth bass"),
        STR16("🎹 Piano"), STR16("🎹 Electric piano"),
        STR16("🎹 Organ"), STR16("🎛 Synthesizer"),
        STR16("🎻 Violin"), STR16("🎻 Viola"), STR16("🎻 Cello"),
        STR16("🎻 Double bass"), STR16("🎻 String section"),
        STR16("🪈 Flute / piccolo"), STR16("🪈 Clarinet"),
        STR16("🪈 Oboe"), STR16("🪈 Bassoon"), STR16("🎷 Saxophone"),
        STR16("🎺 Trumpet"), STR16("🎺 Trombone"),
        STR16("🎺 French horn"), STR16("🎺 Tuba"),
        STR16("🪕 Oud"), STR16("🪕 Qanun"), STR16("🪈 Ney"),
        STR16("🪈 Nay / kawala"), STR16("🪕 Buzuq"),
        STR16("🪕 Saz / bağlama"), STR16("🪕 Sitar"),
        STR16("🪕 Harp"), STR16("🪕 Mandolin"), STR16("🪕 Banjo"),
        STR16("🥁 Drum kit"), STR16("🥁 Darbuka"),
        STR16("🥁 Tabla"), STR16("🥁 Riq"),
        STR16("🥁 Frame drum"), STR16("🥁 Hand percussion"),
        STR16("🎼 Chord accompaniment"), STR16("🎛 Custom instrument profile")
    };
    for (const auto* choice : instrumentChoices) targetInstrument->appendString(choice);
    targetInstrument->setNormalized(0.0);
    parameters.addParameter(targetInstrument);

    return Steinberg::kResultOk;
}



Steinberg::IPlugView* PLUGIN_API HmsController::createView(const char* name) {
#if defined(HMS_ENABLE_VSTGUI)
    if (name != nullptr && std::strcmp(name, Steinberg::Vst::ViewType::kEditor) == 0) {
        return new VSTGUI::VST3Editor(this, "view", "hms.uidesc");
    }
#else
    (void)name;
#endif
    return nullptr;
}

Steinberg::tresult PLUGIN_API HmsController::getState(Steinberg::IBStream* state) {
    if (state == nullptr) return Steinberg::kInvalidArgument;
    Steinberg::int32 magic = 0x484D5331; // HMS1
    Steinberg::int32 version = 1;
    Steinberg::int32 count = getParameterCount();
    Steinberg::int32 written = 0;

    if (state->write(&magic, sizeof(magic), &written) != Steinberg::kResultOk ||
        written != sizeof(magic)) return Steinberg::kResultFalse;
    if (state->write(&version, sizeof(version), &written) != Steinberg::kResultOk ||
        written != sizeof(version)) return Steinberg::kResultFalse;
    if (state->write(&count, sizeof(count), &written) != Steinberg::kResultOk ||
        written != sizeof(count)) return Steinberg::kResultFalse;

    for (Steinberg::int32 i = 0; i < count; ++i) {
        auto* parameter = parameters.getParameterByIndex(i);
        if (parameter == nullptr) continue;
        Steinberg::Vst::ParamID id = parameter->getInfo().id;
        Steinberg::Vst::ParamValue value = parameter->getNormalized();
        if (state->write(&id, sizeof(id), &written) != Steinberg::kResultOk ||
            written != sizeof(id)) return Steinberg::kResultFalse;
        if (state->write(&value, sizeof(value), &written) != Steinberg::kResultOk ||
            written != sizeof(value)) return Steinberg::kResultFalse;
    }
    return Steinberg::kResultOk;
}

Steinberg::tresult PLUGIN_API HmsController::setState(Steinberg::IBStream* state) {
    if (state == nullptr) return Steinberg::kInvalidArgument;
    Steinberg::int32 magic = 0;
    Steinberg::int32 version = 0;
    Steinberg::int32 count = 0;
    Steinberg::int32 read = 0;

    if (state->read(&magic, sizeof(magic), &read) != Steinberg::kResultOk ||
        read != sizeof(magic) || magic != 0x484D5331) return Steinberg::kResultFalse;
    if (state->read(&version, sizeof(version), &read) != Steinberg::kResultOk ||
        read != sizeof(version) || version != 1) return Steinberg::kResultFalse;
    if (state->read(&count, sizeof(count), &read) != Steinberg::kResultOk ||
        read != sizeof(count) || count < 0 || count > 1024) return Steinberg::kResultFalse;

    for (Steinberg::int32 i = 0; i < count; ++i) {
        Steinberg::Vst::ParamID id = 0;
        Steinberg::Vst::ParamValue value = 0.0;
        if (state->read(&id, sizeof(id), &read) != Steinberg::kResultOk ||
            read != sizeof(id)) return Steinberg::kResultFalse;
        if (state->read(&value, sizeof(value), &read) != Steinberg::kResultOk ||
            read != sizeof(value)) return Steinberg::kResultFalse;
        if (auto* parameter = parameters.getParameter(id)) {
            parameter->setNormalized(std::clamp(value, 0.0, 1.0));
        }
    }
    return Steinberg::kResultOk;
}

} // namespace hms::vst3
