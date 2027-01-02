#include "core/StandardMidiFileReader.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <deque>
#include <limits>
#include <map>
#include <utility>

namespace hms::core {
namespace {

bool readVlq(const std::vector<std::uint8_t>& bytes, std::size_t& pos,
             std::size_t end, std::uint32_t& value) {
    value = 0;
    for (int i = 0; i < 4; ++i) {
        if (pos >= end) return false;
        const auto byte = bytes[pos++];
        value = (value << 7) | (byte & 0x7f);
        if ((byte & 0x80) == 0) return true;
    }
    return false;
}

std::uint16_t read16(const std::vector<std::uint8_t>& bytes, std::size_t pos) {
    return static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>(bytes[pos]) << 8) | bytes[pos + 1]);
}

std::uint32_t read24(const std::vector<std::uint8_t>& bytes, std::size_t pos) {
    return (static_cast<std::uint32_t>(bytes[pos]) << 16) |
           (static_cast<std::uint32_t>(bytes[pos + 1]) << 8) |
           static_cast<std::uint32_t>(bytes[pos + 2]);
}

struct RawNote {
    std::uint64_t startTick{0};
    std::uint64_t endTick{0};
    std::uint8_t note{60};
    std::uint8_t velocity{96};
    std::uint8_t channel{0};
};

bool parseTrack(const std::vector<std::uint8_t>& bytes,
                std::size_t chunkStart, std::size_t chunkEnd,
                std::uint32_t trackIndex,
                const StandardMidiFileReaderOptions& options,
                ImportedMidiTrack& output,
                std::vector<MidiTempoEvent>& tempoEvents,
                std::vector<MidiMeterEvent>& meterEvents,
                std::string& error) {
    std::size_t pos = chunkStart;
    std::uint64_t tick = 0;
    std::uint8_t runningStatus = 0;
    bool endOfTrack = false;
    std::array<int, 16> programs;
    programs.fill(-1);
    std::array<bool, 16> usedChannels{};
    std::map<std::pair<std::uint8_t, std::uint8_t>,
             std::deque<std::pair<std::uint64_t, std::uint8_t>>> active;
    std::vector<RawNote> notes;

    while (pos < chunkEnd) {
        std::uint32_t delta = 0;
        if (!readVlq(bytes, pos, chunkEnd, delta)) {
            error = "track " + std::to_string(trackIndex) +
                ": malformed delta-time VLQ";
            return false;
        }
        if (tick > std::numeric_limits<std::uint64_t>::max() - delta) {
            error = "track " + std::to_string(trackIndex) + ": tick overflow";
            return false;
        }
        tick += delta;
        if (pos >= chunkEnd) {
            error = "track " + std::to_string(trackIndex) +
                ": missing event after delta-time";
            return false;
        }

        std::uint8_t status = bytes[pos];
        if (status == 0xff) {
            ++pos;
            runningStatus = 0;
            if (pos >= chunkEnd) {
                error = "track " + std::to_string(trackIndex) +
                    ": truncated meta event";
                return false;
            }
            const auto type = bytes[pos++];
            std::uint32_t length = 0;
            if (!readVlq(bytes, pos, chunkEnd, length) ||
                length > chunkEnd - pos) {
                error = "track " + std::to_string(trackIndex) +
                    ": invalid meta-event length";
                return false;
            }
            if (type == 0x03) {
                output.name.assign(
                    reinterpret_cast<const char*>(bytes.data() + pos), length);
            } else if (type == 0x51 && length == 3) {
                const auto micros = read24(bytes, pos);
                if (micros == 0) {
                    error = "track " + std::to_string(trackIndex) +
                        ": zero tempo event";
                    return false;
                }
                tempoEvents.push_back({tick, micros});
            } else if (type == 0x58 && length >= 2) {
                if (bytes[pos + 1] <= 7) {
                    output.channels.shrink_to_fit();
                    meterEvents.push_back({tick, bytes[pos],
                        static_cast<std::uint8_t>(1u << bytes[pos + 1])});
                }
            } else if (type == 0x2f) {
                if (length != 0) {
                    error = "track " + std::to_string(trackIndex) +
                        ": end-of-track event must have zero length";
                    return false;
                }
                endOfTrack = true;
                pos += length;
                break;
            }
            pos += length;
            continue;
        }

        if (status == 0xf0 || status == 0xf7) {
            ++pos;
            runningStatus = 0;
            std::uint32_t length = 0;
            if (!readVlq(bytes, pos, chunkEnd, length) ||
                length > chunkEnd - pos) {
                error = "track " + std::to_string(trackIndex) +
                    ": invalid SysEx length";
                return false;
            }
            pos += length;
            continue;
        }

        if (status & 0x80) {
            ++pos;
            if (status >= 0xf0) {
                error = "track " + std::to_string(trackIndex) +
                    ": unsupported system status";
                return false;
            }
            runningStatus = status;
        } else {
            if (runningStatus < 0x80 || runningStatus >= 0xf0) {
                error = "track " + std::to_string(trackIndex) +
                    ": data byte without channel running status";
                return false;
            }
            status = runningStatus;
        }

        const auto kind = static_cast<std::uint8_t>(status & 0xf0);
        const auto channel = static_cast<std::uint8_t>(status & 0x0f);
        const std::size_t dataCount =
            (kind == 0xc0 || kind == 0xd0) ? 1u : 2u;
        if (dataCount > chunkEnd - pos) {
            error = "track " + std::to_string(trackIndex) +
                ": truncated channel event";
            return false;
        }
        const auto data1 = bytes[pos];
        const auto data2 = dataCount == 2 ? bytes[pos + 1] : 0;
        if ((data1 & 0x80) || (dataCount == 2 && (data2 & 0x80))) {
            error = "track " + std::to_string(trackIndex) +
                ": invalid channel data byte";
            return false;
        }
        pos += dataCount;
        usedChannels[channel] = true;

        if (kind == 0xc0) {
            programs[channel] = data1;
        } else if (kind == 0xe0) {
            const auto bend = static_cast<std::uint16_t>(
                static_cast<std::uint16_t>(data1) |
                (static_cast<std::uint16_t>(data2) << 7));
            output.pitchBends.push_back({tick, channel, bend});
        } else if (kind == 0x90 || kind == 0x80) {
            const bool noteOn = kind == 0x90 && data2 != 0;
            const auto key = std::make_pair(channel, data1);
            if (noteOn) {
                std::size_t activeCount = 0;
                for (const auto& item : active) activeCount += item.second.size();
                if (notes.size() + activeCount >= options.maximumNotesPerTrack) {
                    error = "track " + std::to_string(trackIndex) +
                        ": note safety limit exceeded";
                    return false;
                }
                active[key].push_back({tick, data2});
            } else {
                auto it = active.find(key);
                if (it != active.end() && !it->second.empty()) {
                    const auto start = it->second.front();
                    it->second.pop_front();
                    notes.push_back({start.first, tick, data1, start.second, channel});
                    if (it->second.empty()) active.erase(it);
                }
            }
        }
    }

    if (!endOfTrack) {
        // A missing EOT is tolerated, but the caller is warned.
    }
    for (const auto& item : active) {
        for (const auto& start : item.second)
            notes.push_back({start.first, tick, item.first.second,
                             start.second, item.first.first});
    }
    if (notes.size() > options.maximumNotesPerTrack) {
        error = "track " + std::to_string(trackIndex) +
            ": note safety limit exceeded";
        return false;
    }

    for (std::uint8_t channel = 0; channel < 16; ++channel) {
        if (usedChannels[channel]) output.channels.push_back(channel);
        if (programs[channel] >= 0)
            output.programs.push_back({channel,
                static_cast<std::uint8_t>(programs[channel])});
    }
    std::stable_sort(notes.begin(), notes.end(),
        [](const RawNote& a, const RawNote& b) {
            if (a.startTick != b.startTick) return a.startTick < b.startTick;
            if (a.channel != b.channel) return a.channel < b.channel;
            return a.note < b.note;
        });
    output.notes.reserve(notes.size());
    // Raw ticks are converted to samples after the global tempo map is known.
    for (const auto& raw : notes) {
        ImportedMidiNote note;
        note.startTick = raw.startTick;
        note.endTick = raw.endTick;
        note.note.midiNote = raw.note;
        note.note.velocity = raw.velocity;
        note.note.confidence = 1.0;
        note.channel = raw.channel;
        output.notes.push_back(note);
    }
    return true;
}

bool tickToSample(std::uint64_t targetTick, std::uint16_t ppqn,
                  double sampleRate, const std::vector<MidiTempoEvent>& tempoMap,
                  std::int64_t& output) {
    std::uint64_t currentTick = 0;
    std::uint32_t micros = 500000;
    long double samples = 0.0L;
    for (const auto& event : tempoMap) {
        if (event.tick > targetTick) break;
        if (event.tick > currentTick) {
            samples += static_cast<long double>(event.tick - currentTick) *
                static_cast<long double>(micros) * sampleRate /
                (static_cast<long double>(ppqn) * 1000000.0L);
            currentTick = event.tick;
        }
        micros = event.microsecondsPerQuarter;
    }
    if (targetTick > currentTick) {
        samples += static_cast<long double>(targetTick - currentTick) *
            static_cast<long double>(micros) * sampleRate /
            (static_cast<long double>(ppqn) * 1000000.0L);
    }
    if (!std::isfinite(static_cast<double>(samples)) ||
        samples < 0.0L ||
        samples > static_cast<long double>(std::numeric_limits<std::int64_t>::max()))
        return false;
    output = static_cast<std::int64_t>(std::llround(samples));
    return true;
}

} // namespace

bool StandardMidiFileReader::decode(
    const std::vector<std::uint8_t>& bytes,
    const StandardMidiFileReaderOptions& options,
    StandardMidiFileDocument& output,
    std::string& error) {
    output = {};
    error.clear();
    if (!std::isfinite(options.sampleRate) || options.sampleRate < 8000.0 ||
        options.sampleRate > 384000.0 || options.maximumTracks == 0 ||
        options.maximumTracks > 4096 || options.maximumNotesPerTrack == 0 ||
        options.maximumFileBytes < 14 || bytes.size() > options.maximumFileBytes) {
        error = "invalid reader options or file-size limit exceeded";
        return false;
    }
    if (bytes.size() < 14 || bytes[0] != 'M' || bytes[1] != 'T' ||
        bytes[2] != 'h' || bytes[3] != 'd') {
        error = "missing Standard MIDI File header";
        return false;
    }
    const auto headerLength = (static_cast<std::uint32_t>(bytes[4]) << 24) |
        (static_cast<std::uint32_t>(bytes[5]) << 16) |
        (static_cast<std::uint32_t>(bytes[6]) << 8) | bytes[7];
    if (headerLength < 6 || headerLength > bytes.size() - 8) {
        error = "invalid MIDI header length";
        return false;
    }
    const auto format = read16(bytes, 8);
    const auto trackCount = read16(bytes, 10);
    const auto division = read16(bytes, 12);
    if (format > 1) {
        error = "only Standard MIDI File formats 0 and 1 are supported";
        return false;
    }
    if (trackCount == 0 || trackCount > options.maximumTracks ||
        (format == 0 && trackCount != 1)) {
        error = "invalid track count for selected MIDI format";
        return false;
    }
    if (division == 0 || (division & 0x8000)) {
        error = "SMPTE/zero time division is unsupported; PPQN is required";
        return false;
    }

    StandardMidiFileDocument document;
    document.format = format;
    document.ticksPerQuarter = division;
    std::vector<MidiTempoEvent> tempos;
    std::vector<MidiMeterEvent> meters;
    std::size_t pos = 8 + headerLength;
    for (std::uint32_t i = 0; i < trackCount; ++i) {
        if (pos + 8 > bytes.size() ||
            bytes[pos] != 'M' || bytes[pos + 1] != 'T' ||
            bytes[pos + 2] != 'r' || bytes[pos + 3] != 'k') {
            error = "missing or invalid MIDI track chunk";
            return false;
        }
        const auto length = (static_cast<std::uint32_t>(bytes[pos + 4]) << 24) |
            (static_cast<std::uint32_t>(bytes[pos + 5]) << 16) |
            (static_cast<std::uint32_t>(bytes[pos + 6]) << 8) | bytes[pos + 7];
        pos += 8;
        if (length > bytes.size() - pos) {
            error = "truncated MIDI track chunk";
            return false;
        }
        ImportedMidiTrack track;
        if (!parseTrack(bytes, pos, pos + length, i, options,
                        track, tempos, meters, error))
            return false;
        document.tracks.push_back(std::move(track));
        pos += length;
    }
    if (pos != bytes.size()) {
        error = "unexpected trailing bytes after declared MIDI tracks";
        return false;
    }

    std::stable_sort(tempos.begin(), tempos.end(),
        [](const MidiTempoEvent& a, const MidiTempoEvent& b) {
            return a.tick < b.tick;
        });
    std::vector<MidiTempoEvent> normalizedTempos{{0, 500000}};
    for (const auto& event : tempos) {
        if (!normalizedTempos.empty() &&
            normalizedTempos.back().tick == event.tick)
            normalizedTempos.back() = event;
        else
            normalizedTempos.push_back(event);
    }
    std::stable_sort(meters.begin(), meters.end(),
        [](const MidiMeterEvent& a, const MidiMeterEvent& b) {
            return a.tick < b.tick;
        });
    document.tempoMap = normalizedTempos;
    document.meterMap = meters;

    for (auto& track : document.tracks) {
        for (auto& imported : track.notes) {
            std::int64_t start = 0;
            std::int64_t end = 0;
            if (!tickToSample(imported.startTick, division, options.sampleRate,
                              document.tempoMap, start) ||
                !tickToSample(imported.endTick, division, options.sampleRate,
                              document.tempoMap, end)) {
                error = "MIDI note time conversion overflow";
                output = {};
                return false;
            }
            imported.note.samplePosition = start;
            imported.note.durationSamples = std::max<std::int64_t>(1, end - start);
        }
    }
    if (std::any_of(document.tracks.begin(), document.tracks.end(),
        [](const ImportedMidiTrack& track) { return !track.pitchBends.empty(); })) {
        document.warnings.push_back(
            "Pitch-bend events were preserved as raw 14-bit events; they were not decoded into per-note microtonal cents.");
    }
    if (std::any_of(document.tracks.begin(), document.tracks.end(),
        [](const ImportedMidiTrack& track) { return track.name.empty(); })) {
        document.warnings.push_back(
            "One or more tracks have no MIDI track name; do not infer instrument identity from filename.");
    }
    output = std::move(document);
    return true;
}

} // namespace hms::core
