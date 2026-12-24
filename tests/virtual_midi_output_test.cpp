#include "bridge/VirtualMidiOutput.h"
#include <cassert>
#include <cstdint>
#include <iostream>

int main() {
    using hms::bridge::VirtualMidiOutput;
    using hms::core::MidiProjectionEvent;
    using hms::core::MidiProjectionKind;
    std::uint32_t packed = 0;

    assert(VirtualMidiOutput::encodeShortMessage(
        {MidiProjectionKind::NoteOn, 0, 2, 60, 100, 1.0}, packed));
    assert(packed == 0x00643C92u);
    assert(VirtualMidiOutput::encodeShortMessage(
        {MidiProjectionKind::NoteOff, 0, 2, 60, 0, 1.0}, packed));
    assert(packed == 0x00003C82u);
    assert(VirtualMidiOutput::encodeShortMessage(
        {MidiProjectionKind::ControlChange, 0, 15, 11, 127, 1.0}, packed));
    assert(packed == 0x007F0BBFu);
    assert(VirtualMidiOutput::encodeShortMessage(
        {MidiProjectionKind::PitchBend, 0, 0, 0, 8192, 1.0}, packed));
    assert(packed == 0x004000E0u);
    assert(VirtualMidiOutput::encodeShortMessage(
        {MidiProjectionKind::PitchBend, 0, 1, 0, 16383, 1.0}, packed));
    assert(packed == 0x007F7FE1u);
    assert(!VirtualMidiOutput::encodeShortMessage(
        {MidiProjectionKind::NoteOn, 0, 16, 60, 100, 1.0}, packed));
    assert(!VirtualMidiOutput::encodeShortMessage(
        {MidiProjectionKind::NoteOn, 0, 0, 128, 100, 1.0}, packed));
    assert(!VirtualMidiOutput::encodeShortMessage(
        {MidiProjectionKind::ControlChange, 0, 0, 11, 128, 1.0}, packed));

    VirtualMidiOutput output;
#ifdef _WIN32
    assert(VirtualMidiOutput::isSupported());
    for (const auto& name : VirtualMidiOutput::deviceNames()) assert(!name.empty());
#else
    assert(!VirtualMidiOutput::isSupported());
    assert(VirtualMidiOutput::deviceNames().empty());
    std::wstring error;
    assert(!output.openByName(L"HMS Virtual MIDI", error));
    assert(!error.empty());
#endif
    std::cout << "Virtual MIDI output encoding/platform tests passed\n";
    return 0;
}
