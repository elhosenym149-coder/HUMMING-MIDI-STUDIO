#include "hms/experimental/wav_reader.hpp"

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

namespace hms::experimental {
namespace {

std::uint16_t read_u16(const std::vector<unsigned char>& bytes, std::size_t offset) {
    return static_cast<std::uint16_t>(bytes[offset]) |
           static_cast<std::uint16_t>(static_cast<std::uint16_t>(bytes[offset + 1]) << 8);
}

std::uint32_t read_u32(const std::vector<unsigned char>& bytes, std::size_t offset) {
    return static_cast<std::uint32_t>(bytes[offset]) |
           (static_cast<std::uint32_t>(bytes[offset + 1]) << 8) |
           (static_cast<std::uint32_t>(bytes[offset + 2]) << 16) |
           (static_cast<std::uint32_t>(bytes[offset + 3]) << 24);
}

bool has_id(const std::vector<unsigned char>& bytes, std::size_t offset,
            const char* id) {
    return bytes.size() >= offset + 4 &&
           bytes[offset] == static_cast<unsigned char>(id[0]) &&
           bytes[offset + 1] == static_cast<unsigned char>(id[1]) &&
           bytes[offset + 2] == static_cast<unsigned char>(id[2]) &&
           bytes[offset + 3] == static_cast<unsigned char>(id[3]);
}

}  // namespace

WavAudio read_pcm16_mono_wav(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Unable to open WAV input: " + path);
    }

    const std::vector<unsigned char> bytes(
        std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());

    if (bytes.size() < 12 || !has_id(bytes, 0, "RIFF") ||
        !has_id(bytes, 8, "WAVE")) {
        throw std::runtime_error("Invalid RIFF/WAVE header");
    }

    bool found_format = false;
    bool found_data = false;
    std::uint16_t audio_format = 0;
    std::uint16_t channels = 0;
    std::uint16_t bits_per_sample = 0;
    std::uint16_t block_align = 0;
    std::uint32_t sample_rate = 0;
    std::vector<unsigned char> pcm;

    std::size_t offset = 12;
    while (offset + 8 <= bytes.size()) {
        const std::uint32_t chunk_size = read_u32(bytes, offset + 4);
        const std::size_t payload = offset + 8;
        if (chunk_size > bytes.size() - payload) {
            throw std::runtime_error("WAV chunk exceeds file boundary");
        }

        if (has_id(bytes, offset, "fmt ")) {
            if (chunk_size < 16) {
                throw std::runtime_error("WAV fmt chunk is too short");
            }
            audio_format = read_u16(bytes, payload);
            channels = read_u16(bytes, payload + 2);
            sample_rate = read_u32(bytes, payload + 4);
            block_align = read_u16(bytes, payload + 12);
            bits_per_sample = read_u16(bytes, payload + 14);
            found_format = true;
        } else if (has_id(bytes, offset, "data")) {
            pcm.assign(bytes.begin() + static_cast<std::ptrdiff_t>(payload),
                       bytes.begin() + static_cast<std::ptrdiff_t>(payload + chunk_size));
            found_data = true;
        }

        const std::size_t padded_size =
            static_cast<std::size_t>(chunk_size) + (chunk_size % 2U);
        if (padded_size > bytes.size() - payload) {
            throw std::runtime_error("WAV chunk padding exceeds file boundary");
        }
        offset = payload + padded_size;
    }

    if (!found_format || !found_data) {
        throw std::runtime_error("WAV must contain fmt and data chunks");
    }
    if (audio_format != 1 || channels != 1 || bits_per_sample != 16 ||
        block_align != 2 || sample_rate == 0) {
        throw std::runtime_error("Only mono PCM16 WAV with a valid sample rate is supported");
    }
    if (pcm.empty() || pcm.size() % 2 != 0) {
        throw std::runtime_error("WAV PCM data is empty or misaligned");
    }

    WavAudio result;
    result.sample_rate_hz = sample_rate;
    result.mono_samples.reserve(pcm.size() / 2);
    for (std::size_t index = 0; index < pcm.size(); index += 2) {
        const std::uint16_t raw = static_cast<std::uint16_t>(pcm[index]) |
            static_cast<std::uint16_t>(static_cast<std::uint16_t>(pcm[index + 1]) << 8);
        const std::int32_t signed_value =
            raw < 0x8000U ? static_cast<std::int32_t>(raw)
                          : static_cast<std::int32_t>(raw) - 0x10000;
        result.mono_samples.push_back(static_cast<double>(signed_value) / 32768.0);
    }
    return result;
}

}  // namespace hms::experimental
