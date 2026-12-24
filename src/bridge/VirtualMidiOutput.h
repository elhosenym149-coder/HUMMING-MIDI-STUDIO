#pragma once
#include "core/MidiExpressionProjector.h"
#include <cstdint>
#include <string>
#include <vector>
namespace hms::bridge {
// Worker-thread transport to an OS MIDI output endpoint. Windows virtual
// endpoints supplied by loopMIDI/Windows MIDI Services are enumerated by WinMM.
// This class does not install or create a virtual MIDI driver or endpoint.
class VirtualMidiOutput {
public:
    VirtualMidiOutput() = default;
    ~VirtualMidiOutput();
    VirtualMidiOutput(const VirtualMidiOutput&) = delete;
    VirtualMidiOutput& operator=(const VirtualMidiOutput&) = delete;
    static std::vector<std::wstring> deviceNames();
    static bool isSupported() noexcept;
    static bool encodeShortMessage(const hms::core::MidiProjectionEvent& event, std::uint32_t& packed) noexcept;
    bool openByName(const std::wstring& name, std::wstring& error);
    bool openDevice(std::uint32_t deviceIndex, std::wstring& error);
    void close() noexcept;
    bool isOpen() const noexcept;
    // Never call from a real-time audio callback.
    bool send(const hms::core::MidiProjectionEvent& event, std::wstring& error);
    bool sendNoteOn(std::uint8_t channel, std::uint8_t note, std::uint8_t velocity, std::wstring& error);
    bool sendNoteOff(std::uint8_t channel, std::uint8_t note, std::uint8_t velocity, std::wstring& error);
    bool sendAllNotesOff(std::wstring& error);
private:
    struct Impl;
    Impl* impl_{nullptr};
};
} // namespace hms::bridge
