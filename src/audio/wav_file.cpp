#include "audio/wav_file.h"

#include "app/user_error.h"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <string_view>

namespace bridge {
namespace {

constexpr uint16_t kPcm = 1;
constexpr uint16_t kFloat = 3;
constexpr uint16_t kExtensible = 0xFFFE;

struct Format {
    uint16_t encoding = 0;
    uint16_t channels = 0;
    uint32_t sampleRate = 0;
    uint16_t bits = 0;
};

/// Both supported platforms are little-endian, like WAV.
template <typename T>
T read(const char* bytes) {
    T value;
    std::memcpy(&value, bytes, sizeof(T));
    return value;
}

[[noreturn]] void unreadable() {
    throw UserError("Diese Audiodatei kann die Bridge nicht als WAV lesen.");
}

std::vector<char> readBytes(const std::filesystem::path& file) {
    std::ifstream stream(file, std::ios::binary | std::ios::ate);
    if (!stream)
        throw UserError("Datei fehlt: " + file.filename().u8string());
    std::vector<char> bytes(static_cast<size_t>(stream.tellg()));
    stream.seekg(0);
    if (!stream.read(bytes.data(), static_cast<std::streamsize>(bytes.size())))
        unreadable();
    return bytes;
}

Format readFormat(std::string_view chunk) {
    if (chunk.size() < 16)
        unreadable();
    Format format{read<uint16_t>(chunk.data()), read<uint16_t>(chunk.data() + 2),
                  read<uint32_t>(chunk.data() + 4), read<uint16_t>(chunk.data() + 14)};
    if (format.encoding == kExtensible && chunk.size() >= 26)
        format.encoding = read<uint16_t>(chunk.data() + 24);
    const bool pcm = format.encoding == kPcm && (format.bits == 16 || format.bits == 24 || format.bits == 32);
    const bool floating = format.encoding == kFloat && (format.bits == 32 || format.bits == 64);
    if ((!pcm && !floating) || format.channels == 0 || format.sampleRate == 0)
        unreadable();
    return format;
}

float readSample(const char* bytes, const Format& format) {
    if (format.encoding == kFloat)
        return format.bits == 32 ? read<float>(bytes) : static_cast<float>(read<double>(bytes));
    if (format.bits == 16)
        return static_cast<float>(read<int16_t>(bytes)) / 32768.0f;
    if (format.bits == 32)
        return static_cast<float>(read<int32_t>(bytes) / 2147483648.0);
    char widened[4] = {0, bytes[0], bytes[1], bytes[2]};
    return static_cast<float>(read<int32_t>(widened) / 2147483648.0);
}

AudioClip decode(std::string_view data, const Format& format) {
    const size_t sampleBytes = format.bits / 8;
    const size_t frames = data.size() / (sampleBytes * format.channels);
    AudioClip clip{static_cast<double>(format.sampleRate), {}};
    clip.channels.assign(format.channels, std::vector<float>(frames));
    const char* position = data.data();
    for (size_t frame = 0; frame < frames; ++frame)
        for (auto& channel : clip.channels) {
            channel[frame] = readSample(position, format);
            position += sampleBytes;
        }
    return clip;
}

} // namespace

AudioClip readWav(const std::filesystem::path& file) {
    const auto bytes = readBytes(file);
    const std::string_view content(bytes.data(), bytes.size());
    if (content.size() < 12 || content.substr(0, 4) != "RIFF" || content.substr(8, 4) != "WAVE")
        unreadable();

    Format format;
    for (size_t offset = 12; offset + 8 <= content.size();) {
        const auto name = content.substr(offset, 4);
        const size_t size = read<uint32_t>(content.data() + offset + 4);
        const auto chunk = content.substr(offset + 8, size);
        if (name == "fmt ")
            format = readFormat(chunk);
        if (name == "data" && format.channels != 0)
            return decode(chunk, format);
        offset += 8 + size + size % 2;
    }
    unreadable();
}

} // namespace bridge
