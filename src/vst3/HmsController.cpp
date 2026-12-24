#include "HmsController.h"
#include "HmsIds.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/base/ustring.h"

#if defined(HMS_ENABLE_VSTGUI)
#include "vstgui/plugin-bindings/vst3editor.h"
#include "vstgui/lib/cfileselector.h"
#include <cstring>
#endif

#include <algorithm>
#include <cmath>
#include <cstring>

namespace {
void copyUtf8ToVstString128(const std::string& input, Steinberg::Vst::String128& output) {
    std::size_t i = 0;
    std::size_t written = 0;
    while (i < input.size() && written < 127) {
        const auto lead = static_cast<unsigned char>(input[i]);
        std::uint32_t codepoint = 0;
        std::size_t length = 0;
        if (lead < 0x80) { codepoint = lead; length = 1; }
        else if ((lead & 0xE0) == 0xC0) { codepoint = lead & 0x1F; length = 2; }
        else if ((lead & 0xF0) == 0xE0) { codepoint = lead & 0x0F; length = 3; }
        else if ((lead & 0xF8) == 0xF0) { codepoint = lead & 0x07; length = 4; }
        else { output[written++] = static_cast<Steinberg::char16>('?'); ++i; continue; }
        if (i + length > input.size()) { output[written++] = static_cast<Steinberg::char16>('?'); break; }
        bool valid = true;
        for (std::size_t j = 1; j < length; ++j) {
            const auto continuation = static_cast<unsigned char>(input[i + j]);
            if ((continuation & 0xC0) != 0x80) { valid = false; break; }
            codepoint = (codepoint << 6) | (continuation & 0x3F);
        }
        if (!valid || codepoint > 0x10FFFF ||
            (codepoint >= 0xD800 && codepoint <= 0xDFFF)) {
            output[written++] = static_cast<Steinberg::char16>('?');
            ++i;
            continue;
        }
        if (codepoint <= 0xFFFF) {
            output[written++] = static_cast<Steinberg::char16>(codepoint);
        } else {
            if (written + 2 > 127) break;
            codepoint -= 0x10000;
            output[written++] = static_cast<Steinberg::char16>(0xD800 + (codepoint >> 10));
            output[written++] = static_cast<Steinberg::char16>(0xDC00 + (codepoint & 0x3FF));
        }
        i += length;
    }
    output[written] = 0;
}
}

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
    inputMode->appendString(STR16("🥁 Beatboxing / percussion (experimental)"));
    inputMode->appendString(STR16("🎙 Recorded instrument (experimental)"));
    inputMode->setNormalized(0.0);
    parameters.addParameter(inputMode);

    auto* targetInstrument = new Steinberg::Vst::StringListParameter(
        STR16("Target Instrument"), kTargetInstrumentParameter);
    targetInstrument->appendString(STR16("🔎 Auto / infer role"));
    targetInstrument->appendString(STR16("🎤 Lead voice"));
    targetInstrument->appendString(STR16("🎸 Acoustic guitar"));
    targetInstrument->appendString(STR16("🎸 Electric guitar"));
    targetInstrument->appendString(STR16("🎸 Classical / nylon guitar"));
    targetInstrument->appendString(STR16("🎸 Bass guitar"));
    targetInstrument->appendString(STR16("🎸 Acoustic bass"));
    targetInstrument->appendString(STR16("🎛 Synth bass"));
    targetInstrument->appendString(STR16("🎹 Piano"));
    targetInstrument->appendString(STR16("🎹 Electric piano"));
    targetInstrument->appendString(STR16("🎹 Organ"));
    targetInstrument->appendString(STR16("🎛 Synthesizer"));
    targetInstrument->appendString(STR16("🎻 Violin"));
    targetInstrument->appendString(STR16("🎻 Viola"));
    targetInstrument->appendString(STR16("🎻 Cello"));
    targetInstrument->appendString(STR16("🎻 Double bass"));
    targetInstrument->appendString(STR16("🎻 String section"));
    targetInstrument->appendString(STR16("🪈 Flute / piccolo"));
    targetInstrument->appendString(STR16("🪈 Clarinet"));
    targetInstrument->appendString(STR16("🪈 Oboe"));
    targetInstrument->appendString(STR16("🪈 Bassoon"));
    targetInstrument->appendString(STR16("🎷 Saxophone"));
    targetInstrument->appendString(STR16("🎺 Trumpet"));
    targetInstrument->appendString(STR16("🎺 Trombone"));
    targetInstrument->appendString(STR16("🎺 French horn"));
    targetInstrument->appendString(STR16("🎺 Tuba"));
    targetInstrument->appendString(STR16("🪕 Oud"));
    targetInstrument->appendString(STR16("🪕 Qanun"));
    targetInstrument->appendString(STR16("🪈 Ney"));
    targetInstrument->appendString(STR16("🪈 Nay / kawala"));
    targetInstrument->appendString(STR16("🪕 Buzuq"));
    targetInstrument->appendString(STR16("🪕 Saz / bağlama"));
    targetInstrument->appendString(STR16("🪕 Sitar"));
    targetInstrument->appendString(STR16("🪕 Harp"));
    targetInstrument->appendString(STR16("🪕 Mandolin"));
    targetInstrument->appendString(STR16("🪕 Banjo"));
    targetInstrument->appendString(STR16("🥁 Drum kit"));
    targetInstrument->appendString(STR16("🥁 Darbuka"));
    targetInstrument->appendString(STR16("🥁 Tabla"));
    targetInstrument->appendString(STR16("🥁 Riq"));
    targetInstrument->appendString(STR16("🥁 Frame drum"));
    targetInstrument->appendString(STR16("🥁 Hand percussion"));
    targetInstrument->appendString(STR16("🎼 Chord accompaniment"));
    targetInstrument->appendString(STR16("🎛 Custom instrument profile"));
    targetInstrument->setNormalized(0.0);
    parameters.addParameter(targetInstrument);
    auto* virtualMidi = new Steinberg::Vst::StringListParameter(
        STR16("Virtual MIDI Keyboard"), kVirtualMidiKeyboardParameter);
    virtualMidi->appendString(STR16("Off"));
    virtualMidi->appendString(STR16("On"));
    virtualMidi->setNormalized(0.0);
    parameters.addParameter(virtualMidi);

    auto* captureEnabled = new Steinberg::Vst::StringListParameter(
        STR16("Capture Take"), kCaptureEnabledParameter);
    captureEnabled->appendString(STR16("Off"));
    captureEnabled->appendString(STR16("Record"));
    captureEnabled->setNormalized(0.0);
    parameters.addParameter(captureEnabled);

    parameters.addParameter(new Steinberg::Vst::RangeParameter(
        STR16("Manual Tempo"), kManualTempoParameter, STR16("BPM"),
        20.0, 300.0, 120.0, 280));

    auto* hostTempoSync = new Steinberg::Vst::StringListParameter(
        STR16("Host Tempo Sync"), kHostTempoSyncParameter);
    hostTempoSync->appendString(STR16("Manual"));
    hostTempoSync->appendString(STR16("Follow DAW"));
    hostTempoSync->setNormalized(0.0);
    parameters.addParameter(hostTempoSync);

    auto* virtualMidiStatus = new Steinberg::Vst::StringListParameter(
        STR16("Virtual MIDI Status"), kVirtualMidiStatusParameter);
    virtualMidiStatus->appendString(STR16("Off"));
    virtualMidiStatus->appendString(STR16("Searching for HMS Virtual MIDI"));
    virtualMidiStatus->appendString(STR16("Connected"));
    virtualMidiStatus->getInfo().flags &= ~Steinberg::Vst::ParameterInfo::kCanAutomate;
    virtualMidiStatus->getInfo().flags |= Steinberg::Vst::ParameterInfo::kIsReadOnly;
    virtualMidiStatus->setNormalized(0.0);
    parameters.addParameter(virtualMidiStatus);

    auto* takeSelection = new Steinberg::Vst::StringListParameter(
        STR16("Recorded Take"), kTakeSelectionParameter);
    takeSelection->appendString(STR16("Refresh to load takes"));
    takeSelection->getInfo().flags &= ~Steinberg::Vst::ParameterInfo::kCanAutomate;
    takeSelection->setNormalized(0.0);
    parameters.addParameter(takeSelection);

    auto* refreshTakes = new Steinberg::Vst::StringListParameter(
        STR16("Refresh Takes"), kRefreshTakesParameter);
    refreshTakes->appendString(STR16("Idle"));
    refreshTakes->appendString(STR16("Refresh"));
    refreshTakes->getInfo().flags &= ~Steinberg::Vst::ParameterInfo::kCanAutomate;
    refreshTakes->setNormalized(0.0);
    parameters.addParameter(refreshTakes);

    auto* exportMidi = new Steinberg::Vst::StringListParameter(
        STR16("Export Selected MIDI"), kExportMidiParameter);
    exportMidi->appendString(STR16("Idle"));
    exportMidi->appendString(STR16("Choose MIDI File..."));
    exportMidi->getInfo().flags &= ~Steinberg::Vst::ParameterInfo::kCanAutomate;
    exportMidi->setNormalized(0.0);
    parameters.addParameter(exportMidi);

    auto* exportStatus = new Steinberg::Vst::StringListParameter(
        STR16("MIDI Export Status"), kExportStatusParameter);
    exportStatus->appendString(STR16("Idle"));
    exportStatus->appendString(STR16("Exporting"));
    exportStatus->appendString(STR16("Exported"));
    exportStatus->appendString(STR16("Failed"));
    exportStatus->getInfo().flags &= ~Steinberg::Vst::ParameterInfo::kCanAutomate;
    exportStatus->getInfo().flags |= Steinberg::Vst::ParameterInfo::kIsReadOnly;
    exportStatus->setNormalized(0.0);
    parameters.addParameter(exportStatus);

    auto* checkExport = new Steinberg::Vst::StringListParameter(
        STR16("Check Export Status"), kCheckExportStatusParameter);
    checkExport->appendString(STR16("Idle"));
    checkExport->appendString(STR16("Check"));
    checkExport->getInfo().flags &= ~Steinberg::Vst::ParameterInfo::kCanAutomate;
    checkExport->setNormalized(0.0);
    parameters.addParameter(checkExport);
    return Steinberg::kResultOk;
}



Steinberg::IPlugView* PLUGIN_API HmsController::createView(const char* name) {
#if defined(HMS_ENABLE_VSTGUI)
    if (name != nullptr && std::strcmp(name, Steinberg::Vst::ViewType::kEditor) == 0) {
        auto* editor = new VSTGUI::VST3Editor(this, "view", "hms.uidesc");
        requestTakeList();
        return editor;
    }
#else
    (void)name;
#endif
    return nullptr;
}


void HmsController::requestTakeList() {
    auto* message = allocateMessage();
    if (message == nullptr) return;
    message->setMessageID("HMS_TAKE_LIST_REQUEST");
    (void)sendMessage(message);
    message->release();
}

void HmsController::requestExportStatus() {
    auto* message = allocateMessage();
    if (message == nullptr) return;
    message->setMessageID("HMS_EXPORT_STATUS_REQUEST");
    (void)sendMessage(message);
    message->release();
}

void HmsController::beginMidiExport() {
#if defined(HMS_ENABLE_VSTGUI)
    if (takeNames_.empty()) {
        requestTakeList();
        return;
    }
    const auto* selection = parameters.getParameter(kTakeSelectionParameter);
    if (selection == nullptr) return;
    const int selected = static_cast<int>(std::lround(
        selection->getNormalized() * static_cast<double>(takeNames_.size()))) - 1;
    if (selected < 0 || static_cast<std::size_t>(selected) >= takeNames_.size())
        return;

    auto* selector = VSTGUI::CNewFileSelector::create(
        nullptr, VSTGUI::CNewFileSelector::kSelectSaveFile);
    if (selector == nullptr) return;
    const VSTGUI::CFileExtension midiExtension(
        VSTGUI::UTF8String("Standard MIDI"), VSTGUI::UTF8String("mid"),
        VSTGUI::UTF8String("audio/midi"));
    selector->setTitle("Export HMS Performance as MIDI");
    const auto& exportName = static_cast<std::size_t>(selected) < takeFileNames_.size()
        ? takeFileNames_[static_cast<std::size_t>(selected)]
        : takeNames_[static_cast<std::size_t>(selected)];
    selector->setDefaultSaveName(exportName + ".mid");
    selector->addFileExtension(midiExtension);
    selector->setDefaultExtension(midiExtension);
    const bool launched = selector->run([this, selected](VSTGUI::CNewFileSelector* completed) {
        if (completed->getNumSelectedFiles() == 0) return;
        const VSTGUI::UTF8String selectedPath(completed->getSelectedFile(0));
        const auto& path = selectedPath.getString();
        auto* message = allocateMessage();
        if (message == nullptr) return;
        message->setMessageID("HMS_EXPORT_REQUEST");
        if (auto* attributes = message->getAttributes()) {
            (void)attributes->setInt("take", selected);
            (void)attributes->setBinary("path", path.data(),
                static_cast<Steinberg::uint32>(path.size()));
        }
        (void)sendMessage(message);
        message->release();
    });
    selector->forget();
    if (!launched) return;
#endif
}

Steinberg::tresult PLUGIN_API HmsController::setParamNormalized(
    Steinberg::Vst::ParamID tag, Steinberg::Vst::ParamValue value) {
    const auto result = EditController::setParamNormalized(tag, value);
    if (result != Steinberg::kResultOk) return result;
    if (value >= 0.5) {
        if (tag == kRefreshTakesParameter) {
            requestTakeList();
            (void)EditController::setParamNormalized(tag, 0.0);
        } else if (tag == kExportMidiParameter) {
            beginMidiExport();
            (void)EditController::setParamNormalized(tag, 0.0);
        } else if (tag == kCheckExportStatusParameter) {
            requestExportStatus();
            (void)EditController::setParamNormalized(tag, 0.0);
        }
    }
    return result;
}

Steinberg::tresult PLUGIN_API HmsController::notify(Steinberg::Vst::IMessage* message) {
    if (message == nullptr || message->getMessageID() == nullptr)
        return Steinberg::kInvalidArgument;
    const char* id = message->getMessageID();
    auto* attributes = message->getAttributes();
    if (attributes == nullptr) return Steinberg::kResultFalse;

    if (std::strcmp(id, "HMS_TAKE_LIST") == 0) {
        Steinberg::int64 count = 0;
        if (attributes->getInt("count", count) != Steinberg::kResultTrue ||
            count < 0 || count > 4096) return Steinberg::kResultFalse;
        auto* parameter = dynamic_cast<Steinberg::Vst::StringListParameter*>(
            parameters.getParameter(kTakeSelectionParameter));
        if (parameter == nullptr) return Steinberg::kResultFalse;

        std::vector<std::string> refreshedNames;
        std::vector<std::string> refreshedFileNames;
        refreshedNames.reserve(static_cast<std::size_t>(count));
        refreshedFileNames.reserve(static_cast<std::size_t>(count));
        for (std::size_t i = 0; i < static_cast<std::size_t>(count); ++i) {
            const auto key = "take" + std::to_string(i);
            const auto fileKey = "takeFileName" + std::to_string(i);
            const void* bytes = nullptr;
            Steinberg::uint32 size = 0;
            if (attributes->getBinary(key.c_str(), bytes, size) != Steinberg::kResultTrue ||
                bytes == nullptr || size == 0 || size > 4096) continue;
            refreshedNames.emplace_back(static_cast<const char*>(bytes), size);
            const void* fileBytes = nullptr;
            Steinberg::uint32 fileSize = 0;
            if (attributes->getBinary(fileKey.c_str(), fileBytes, fileSize) == Steinberg::kResultTrue &&
                fileBytes != nullptr && fileSize > 0 && fileSize <= 4096) {
                refreshedFileNames.emplace_back(static_cast<const char*>(fileBytes), fileSize);
            } else {
                refreshedFileNames.push_back(refreshedNames.back());
            }
        }
        if (refreshedNames != takeNames_ || refreshedFileNames != takeFileNames_) {
            parameter->clear();
            Steinberg::Vst::String128 placeholder{};
            copyUtf8ToVstString128("Refresh to load takes", placeholder);
            parameter->appendString(placeholder);
            for (const auto& name : refreshedNames) {
                Steinberg::Vst::String128 label{};
                copyUtf8ToVstString128(name, label);
                parameter->appendString(label);
            }
            takeNames_ = std::move(refreshedNames);
            takeFileNames_ = std::move(refreshedFileNames);
            (void)EditController::setParamNormalized(kTakeSelectionParameter, 0.0);
            if (componentHandler != nullptr)
                (void)componentHandler->restartComponent(Steinberg::Vst::kParamValuesChanged);
        }
        return Steinberg::kResultOk;
    }

    if (std::strcmp(id, "HMS_EXPORT_STATUS") == 0) {
        Steinberg::int64 state = 0;
        if (attributes->getInt("state", state) == Steinberg::kResultTrue) {
            const double normalized = static_cast<double>(
                std::clamp<Steinberg::int64>(state, 0, 3)) / 3.0;
            (void)EditController::setParamNormalized(kExportStatusParameter, normalized);
        }
        return Steinberg::kResultOk;
    }
    return Steinberg::kResultFalse;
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
