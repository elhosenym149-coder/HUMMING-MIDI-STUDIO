#include "bridge/VirtualMidiOutput.h"
#include <algorithm>
#include <cwctype>
#include <mutex>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#endif
namespace hms::bridge {
#ifdef _WIN32
namespace {
std::wstring folded(std::wstring value) {
    std::transform(value.begin(), value.end(), value.begin(),
        [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
    return value;
}
}
#endif
struct VirtualMidiOutput::Impl {
#ifdef _WIN32
    HMIDIOUT handle{nullptr};
    mutable std::mutex mutex;
#endif
};
VirtualMidiOutput::~VirtualMidiOutput() { close(); delete impl_; }
bool VirtualMidiOutput::isSupported() noexcept {
#ifdef _WIN32
    return true;
#else
    return false;
#endif
}
bool VirtualMidiOutput::encodeShortMessage(
    const hms::core::MidiProjectionEvent& event, std::uint32_t& packed) noexcept {
    using Kind = hms::core::MidiProjectionKind;
    if (event.channel > 15 || event.data1 > 127 || event.data2 > 16383) return false;
    std::uint8_t status = 0;
    std::uint8_t first = event.data1;
    std::uint8_t second = 0;
    switch (event.kind) {
    case Kind::NoteOn:
        if (event.data2 > 127) return false;
        status = static_cast<std::uint8_t>(0x90 | event.channel);
        second = static_cast<std::uint8_t>(event.data2);
        break;
    case Kind::NoteOff:
        if (event.data2 > 127) return false;
        status = static_cast<std::uint8_t>(0x80 | event.channel);
        second = static_cast<std::uint8_t>(event.data2);
        break;
    case Kind::ControlChange:
        if (event.data2 > 127) return false;
        status = static_cast<std::uint8_t>(0xB0 | event.channel);
        second = static_cast<std::uint8_t>(event.data2);
        break;
    case Kind::PitchBend:
        status = static_cast<std::uint8_t>(0xE0 | event.channel);
        first = static_cast<std::uint8_t>(event.data2 & 0x7F);
        second = static_cast<std::uint8_t>((event.data2 >> 7) & 0x7F);
        break;
    }
    packed = static_cast<std::uint32_t>(status) |
        (static_cast<std::uint32_t>(first) << 8) |
        (static_cast<std::uint32_t>(second) << 16);
    return true;
}
std::vector<std::wstring> VirtualMidiOutput::deviceNames() {
    std::vector<std::wstring> names;
#ifdef _WIN32
    const auto count = midiOutGetNumDevs();
    names.reserve(count);
    for (UINT i = 0; i < count; ++i) {
        MIDIOUTCAPSW caps{};
        if (midiOutGetDevCapsW(i, &caps, sizeof(caps)) == MMSYSERR_NOERROR)
            names.emplace_back(caps.szPname);
    }
#endif
    return names;
}
bool VirtualMidiOutput::openByName(const std::wstring& name, std::wstring& error) {
#ifdef _WIN32
    if (name.empty()) { error = L"Choose a MIDI output endpoint name."; return false; }
    const auto names = deviceNames();
    const auto wanted = folded(name);
    UINT exact = static_cast<UINT>(-1), match = static_cast<UINT>(-1);
    unsigned matches = 0;
    for (UINT i = 0; i < names.size(); ++i) {
        const auto candidate = folded(names[i]);
        if (candidate == wanted) { exact = i; break; }
        if (candidate.find(wanted) != std::wstring::npos) { match = i; ++matches; }
    }
    if (exact != static_cast<UINT>(-1)) return openDevice(exact, error);
    if (matches == 0) { error = L"No MIDI output endpoint matched. Create a virtual port first."; return false; }
    if (matches > 1) { error = L"Multiple MIDI endpoints matched; use the full device name."; return false; }
    return openDevice(match, error);
#else
    (void)name; error = L"Virtual MIDI output is currently implemented for Windows only."; return false;
#endif
}
bool VirtualMidiOutput::openDevice(std::uint32_t deviceIndex, std::wstring& error) {
#ifdef _WIN32
    if (deviceIndex >= midiOutGetNumDevs()) { error = L"MIDI output device index is out of range."; return false; }
    if (!impl_) impl_ = new Impl();
    std::lock_guard<std::mutex> lock(impl_->mutex);
    if (impl_->handle) { midiOutReset(impl_->handle); midiOutClose(impl_->handle); impl_->handle = nullptr; }
    const auto result = midiOutOpen(&impl_->handle, deviceIndex, 0, 0, CALLBACK_NULL);
    if (result != MMSYSERR_NOERROR) {
        impl_->handle = nullptr;
        wchar_t message[MAXERRORLENGTH]{};
        error = midiOutGetErrorTextW(result, message, MAXERRORLENGTH) == MMSYSERR_NOERROR
            ? message : L"Windows could not open the selected MIDI endpoint.";
        return false;
    }
    error.clear(); return true;
#else
    (void)deviceIndex; error = L"Virtual MIDI output is currently implemented for Windows only."; return false;
#endif
}
void VirtualMidiOutput::close() noexcept {
#ifdef _WIN32
    if (!impl_) return;
    std::lock_guard<std::mutex> lock(impl_->mutex);
    if (impl_->handle) { midiOutReset(impl_->handle); midiOutClose(impl_->handle); impl_->handle = nullptr; }
#endif
}
bool VirtualMidiOutput::isOpen() const noexcept {
#ifdef _WIN32
    if (!impl_) return false;
    std::lock_guard<std::mutex> lock(impl_->mutex);
    return impl_->handle != nullptr;
#else
    return false;
#endif
}
bool VirtualMidiOutput::send(const hms::core::MidiProjectionEvent& event, std::wstring& error) {
    std::uint32_t packed = 0;
    if (!encodeShortMessage(event, packed)) {
        error = L"Invalid MIDI channel or data value.";
        return false;
    }
#ifdef _WIN32
    if (!impl_) { error = L"No MIDI output endpoint is open."; return false; }
    std::lock_guard<std::mutex> lock(impl_->mutex);
    if (!impl_->handle) { error = L"No MIDI output endpoint is open."; return false; }
    const auto result = midiOutShortMsg(impl_->handle, static_cast<DWORD>(packed));
    if (result != MMSYSERR_NOERROR) {
        wchar_t message[MAXERRORLENGTH]{};
        error = midiOutGetErrorTextW(result, message, MAXERRORLENGTH) == MMSYSERR_NOERROR
            ? message : L"Windows failed to send a MIDI message.";
        return false;
    }
    error.clear(); return true;
#else
    (void)packed;
    error = L"Virtual MIDI output is currently implemented for Windows only."; return false;
#endif
}
bool VirtualMidiOutput::sendNoteOn(std::uint8_t channel, std::uint8_t note,
                                   std::uint8_t velocity, std::wstring& error) {
    return send({hms::core::MidiProjectionKind::NoteOn, 0, channel, note, velocity, 1.0}, error);
}
bool VirtualMidiOutput::sendNoteOff(std::uint8_t channel, std::uint8_t note,
                                    std::uint8_t velocity, std::wstring& error) {
    return send({hms::core::MidiProjectionKind::NoteOff, 0, channel, note, velocity, 1.0}, error);
}
bool VirtualMidiOutput::sendAllNotesOff(std::wstring& error) {
    for (std::uint8_t channel = 0; channel < 16; ++channel) {
        if (!send({hms::core::MidiProjectionKind::ControlChange, 0, channel, 123, 0, 1.0}, error)) return false;
    }
    return true;
}
} // namespace hms::bridge
