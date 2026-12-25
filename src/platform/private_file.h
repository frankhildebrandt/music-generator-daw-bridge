#pragma once

#include <filesystem>
#include <string_view>

namespace bridge {

/// Replace a file atomically. Only the current user can read it at any moment.
void writePrivateFile(const std::filesystem::path& file, std::string_view content);

} // namespace bridge
