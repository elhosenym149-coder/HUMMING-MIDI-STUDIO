#include "core/StandardMidiFileWriter.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <utility>

namespace hms::core {
namespace {
constexpr std::uint32_t kMaxVlq = 0x0FFFFFFFu;

void put16(std::vector<std::uint8_t>& out, std::uint16_t value) {
    out.push_back(static_cast<std::uint8_t>((value >> 8) & 0xff));
    out.push_back(static_cast<std::uint8_t>(value & 0xff));
}
void put32(std::vector<std::uint8_t>& out, std::uint32_t value) {
    out.push_back(static_cast<std::uint8_t>((value >> 24) & 0xff));
    out.push_back(static_cast<std::uint8_t>((value >> 16) & 0xff));
    out.push_back(static_cast<std::uint8_t>((value >> 8) & 0xff));
    out.push_back(static_cast<std::uint8_t>(value & 0xff));
}
void putTextMeta(std::vector<std::uint8_t>& track, std::uint8_t type,
                 const std::string& text) {
    track.push_back(0x00);
    track.push_back(0xff);
    track.push_back(type);
    track.push_back(static_cast<std::uint8_t>(text.size()));
    track.insert(track.end(), text.begin(), text.end());
}
void putVlq(std::vector<std::uint8_t>& out, std::uint32_t value) {
    std::uint8_t buffer[4]{};
    int count = 0;
    buffer[count++] = static_cast<std::uint8_t>(value & 0x7f);
    while ((value >>= 7) != 0)
        buffer[count++] = static_cast<std::uint8_t>((value & 0x7f) | 0x80);
    while (count > 0) out.push_back(buffer[--count]);
}
void finishTrack(std::vector<std::uint8_t>& track) {
    track.push_back(0x00);
    track.push_back(0xff);
    track.push_back(0x2f);
    track.push_back(0x00);
}
void appendTrackChunk(std::vector<std::uint8_t>& file,
                      const std::vector<std::uint8_t>& track) {
    file.insert(file.end(), {'M','T','r','k'});
    put32(file, static_cast<std::uint32_t>(track.size()));
    file.insert(file.end(), track.begin(), track.end());
}
struct TimedMidi {
    std::uint64_t tick{0};
    std::uint8_t status{0};
    std::uint8_t data1{0};
    std::uint8_t data2{0};
    std::uint8_t size{3};
    std::uint8_t priority{0};
};
std::uint8_t eventPriority(MidiProjectionKind kind) {
    switch (kind) {
    case MidiProjectionKind::NoteOff: return 0;
    case MidiProjectionKind::PitchBend: return 1;
    case MidiProjectionKind::ControlChange: return 2;
    case MidiProjectionKind::NoteOn: return 3;
    }
    return 4;
}
bool toTick(std::int64_t sample, const StandardMidiFileOptions& options,
            std::uint64_t& tick) {
    if (sample < 0) return false;
    const long double value = static_cast<long double>(sample) *
        static_cast<long double>(options.tempoBpm) *
        static_cast<long double>(options.ticksPerQuarter) /
        (static_cast<long double>(options.sampleRate) * 60.0L);
    if (!std::isfinite(static_cast<double>(value)) ||
        value > static_cast<long double>(std::numeric_limits<std::uint64_t>::max()))
        return false;
    tick = static_cast<std::uint64_t>(std::llround(value));
    return true;
}
bool validEvent(const MidiProjectionEvent& event, std::uint8_t channel) {
    if (event.channel != channel || event.samplePosition < 0) return false;
    switch (event.kind) {
    case MidiProjectionKind::NoteOn:
        return event.data1 <= 127 && event.data2 >= 1 && event.data2 <= 127;
    case MidiProjectionKind::NoteOff:
        return event.data1 <= 127 && event.data2 <= 127;
    case MidiProjectionKind::PitchBend:
        return event.data2 <= 16383;
    case MidiProjectionKind::ControlChange:
        return event.data1 <= 127 && event.data2 <= 127;
    }
    return false;
}
}

bool StandardMidiFileWriter::encode(
    const std::vector<TrackMidiProjection>& tracks,
    const StandardMidiFileOptions& options,
    std::vector<std::uint8_t>& output,
    StandardMidiFileSummary& summary) {
    if (!std::isfinite(options.sampleRate) || options.sampleRate < 8000.0 ||
        options.sampleRate > 384000.0 || !std::isfinite(options.tempoBpm) ||
        options.tempoBpm < 20.0 || options.tempoBpm > 300.0 ||
        options.ticksPerQuarter < 24 || options.ticksPerQuarter > 9600 ||
        tracks.size() >= std::numeric_limits<std::uint16_t>::max())
        return false;

    StandardMidiFileSummary local{};
    local.tracks = static_cast<std::uint16_t>(tracks.size() + 1);
    std::vector<std::vector<std::uint8_t>> chunks;
    chunks.reserve(tracks.size() + 1);

    std::vector<std::uint8_t> tempoTrack;
    putTextMeta(tempoTrack, 0x03, "HMS Tempo Map");
    const auto micros = static_cast<std::uint32_t>(std::llround(60000000.0 / options.tempoBpm));
    tempoTrack.push_back(0x00);
    tempoTrack.push_back(0xff);
    tempoTrack.push_back(0x51);
    tempoTrack.push_back(0x03);
    tempoTrack.push_back(static_cast<std::uint8_t>((micros >> 16) & 0xff));
    tempoTrack.push_back(static_cast<std::uint8_t>((micros >> 8) & 0xff));
    tempoTrack.push_back(static_cast<std::uint8_t>(micros & 0xff));
    finishTrack(tempoTrack);
    chunks.push_back(std::move(tempoTrack));

    for (const auto& source : tracks) {
        if (source.instrumentName.empty() || source.instrumentName.size() > 127 ||
            source.channel > 15 || source.pitchBendRangeSemitones < 1 ||
            source.pitchBendRangeSemitones > 24)
            return false;

        std::vector<TimedMidi> events;
        events.reserve(source.events.size() + 6);
        bool hasBend = false;
        for (const auto& event : source.events) {
            if (!validEvent(event, source.channel)) return false;
            std::uint64_t tick = 0;
            if (!toTick(event.samplePosition, options, tick)) return false;
            if (tick > local.durationTicks) local.durationTicks = tick;
            TimedMidi item{};
            item.tick = tick;
            item.priority = eventPriority(event.kind);
            const auto statusChannel = static_cast<std::uint8_t>(0x0f & source.channel);
            switch (event.kind) {
            case MidiProjectionKind::NoteOn:
                item.status = static_cast<std::uint8_t>(0x90 | statusChannel);
                item.data1 = event.data1;
                item.data2 = static_cast<std::uint8_t>(event.data2);
                ++local.notes;
                break;
            case MidiProjectionKind::NoteOff:
                item.status = static_cast<std::uint8_t>(0x80 | statusChannel);
                item.data1 = event.data1;
                item.data2 = static_cast<std::uint8_t>(event.data2);
                break;
            case MidiProjectionKind::PitchBend:
                item.status = static_cast<std::uint8_t>(0xe0 | statusChannel);
                item.data1 = static_cast<std::uint8_t>(event.data2 & 0x7f);
                item.data2 = static_cast<std::uint8_t>((event.data2 >> 7) & 0x7f);
                hasBend = true;
                ++local.pitchBends;
                break;
            case MidiProjectionKind::ControlChange:
                item.status = static_cast<std::uint8_t>(0xb0 | statusChannel);
                item.data1 = event.data1;
                item.data2 = static_cast<std::uint8_t>(event.data2);
                ++local.controlChanges;
                break;
            }
            events.push_back(item);
        }

        // Configure the channel's pitch-bend sensitivity before any notes.
        if (hasBend) {
            const auto ch = static_cast<std::uint8_t>(0xb0 | source.channel);
            const std::uint8_t rpn[][3] = {
                {ch, 101, 0}, {ch, 100, 0},
                {ch, 6, source.pitchBendRangeSemitones}, {ch, 38, 0},
                {ch, 101, 127}, {ch, 100, 127}
            };
            for (const auto& cc : rpn)
                events.push_back({0, cc[0], cc[1], cc[2], 3, 2});
        }

        std::stable_sort(events.begin(), events.end(),
            [](const TimedMidi& a, const TimedMidi& b) {
                if (a.tick != b.tick) return a.tick < b.tick;
                return a.priority < b.priority;
            });

        std::vector<std::uint8_t> chunk;
        putTextMeta(chunk, 0x03, source.instrumentName);
        std::uint64_t previousTick = 0;
        for (const auto& event : events) {
            if (event.tick < previousTick) return false;
            const auto delta = event.tick - previousTick;
            if (delta > kMaxVlq) return false;
            putVlq(chunk, static_cast<std::uint32_t>(delta));
            chunk.push_back(event.status);
            chunk.push_back(event.data1);
            if (event.size == 3) chunk.push_back(event.data2);
            previousTick = event.tick;
        }
        finishTrack(chunk);
        chunks.push_back(std::move(chunk));
    }

    std::vector<std::uint8_t> encoded;
    encoded.reserve(14 + chunks.size() * 16);
    encoded.insert(encoded.end(), {'M','T','h','d'});
    put32(encoded, 6);
    put16(encoded, 1); // Type 1: independent synchronous tracks.
    put16(encoded, local.tracks);
    put16(encoded, options.ticksPerQuarter);
    for (const auto& chunk : chunks) {
        if (chunk.size() > std::numeric_limits<std::uint32_t>::max()) return false;
        appendTrackChunk(encoded, chunk);
    }
    output.swap(encoded);
    summary = local;
    return true;
}

} // namespace hms::core
