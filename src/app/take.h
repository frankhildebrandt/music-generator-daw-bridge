#pragma once

#include <nlohmann/json.hpp>

#include <filesystem>
#include <string>

namespace bridge {

/// One generated song on disk. With ARA it also knows which part of a clip it replaces.
struct Take {
    std::string song;
    std::string title;
    std::filesystem::path file;
    double start = 0;   ///< Seconds in the clip's audio, where the replaced part begins.
    double seconds = 0; ///< Length of the replaced part.
};

inline void to_json(nlohmann::json& json, const Take& take) {
    json = {{"song", take.song}, {"title", take.title}, {"file", take.file.u8string()},
            {"start", take.start}, {"seconds", take.seconds}};
}

inline void from_json(const nlohmann::json& json, Take& take) {
    take.song = json.value("song", "");
    take.title = json.value("title", "");
    take.file = std::filesystem::u8path(json.value("file", ""));
    take.start = json.value("start", 0.0);
    take.seconds = json.value("seconds", 0.0);
}

} // namespace bridge
