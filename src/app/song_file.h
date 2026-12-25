#pragma once

#include <filesystem>
#include <string>

namespace bridge {

/// Copy a finished song into the bridge's own folder and return the new file. Never overwrites.
std::filesystem::path collectSong(const std::filesystem::path& source, const std::filesystem::path& folder,
                                  const std::string& title);

} // namespace bridge
