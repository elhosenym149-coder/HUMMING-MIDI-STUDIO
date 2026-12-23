#include "bridge/VirtualMidiOutput.h"
#include <cassert>
#include <iostream>
int main() {
    using hms::bridge::VirtualMidiOutput;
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
    std::cout << "Virtual MIDI output platform contract passed\n";
    return 0;
}
