#pragma once

#include <filesystem>
#include <string>

namespace bridge {

/// Show a file in the Finder or Explorer.
void revealFile(const std::filesystem::path& file);

/// Name and version of the program that loaded the plug-in, as it calls itself.
std::string hostProgram();

} // namespace bridge
