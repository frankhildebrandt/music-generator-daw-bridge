#include "app/song_file.h"

#include "app/user_error.h"

namespace bridge {
namespace {

namespace fs = std::filesystem;

constexpr size_t kLongestName = 60;

/// Keep a title usable as a file name on macOS and Windows, without splitting a UTF-8 character.
std::string safeName(const std::string& title) {
    std::string name;
    for (const char c : title) {
        const auto byte = static_cast<unsigned char>(c);
        const bool forbidden = byte < 0x20 || std::string_view("/\\:*?\"<>|").find(c) != std::string_view::npos;
        name += forbidden ? ' ' : c;
    }
    if (name.size() > kLongestName) {
        size_t end = kLongestName;
        while (end > 0 && (static_cast<unsigned char>(name[end]) & 0xC0) == 0x80)
            --end;
        name.resize(end);
    }
    const auto first = name.find_first_not_of(" .");
    if (first == std::string::npos)
        return "Music Generator";
    return name.substr(first, name.find_last_not_of(" .") - first + 1);
}

[[noreturn]] void explain(const std::error_code& error) {
    if (error == std::errc::permission_denied || error == std::errc::operation_not_permitted)
        throw UserError("Die DAW darf die Songs von Music Generator nicht lesen. Bitte dort unter "
                        "Einstellungen den Bibliotheksort in einen normalen Ordner verlegen, z. B. in „Musik“.");
    throw UserError("Der Song konnte nicht kopiert werden: " + error.message());
}

} // namespace

fs::path collectSong(const fs::path& source, const fs::path& folder, const std::string& title) {
    std::error_code error;
    fs::create_directories(folder, error);
    if (error)
        explain(error);
    const auto name = safeName(title);
    const auto extension = source.extension().string();
    for (int number = 1;; ++number) {
        const auto suffix = number == 1 ? "" : " " + std::to_string(number);
        const auto target = folder / fs::u8path(name + suffix + extension);
        if (fs::copy_file(source, target, error))
            return target;
        if (error != std::errc::file_exists)
            explain(error);
    }
}

} // namespace bridge
