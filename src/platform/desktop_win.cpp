#include "platform/desktop.h"

#include <ShlObj.h>
#include <Windows.h>

namespace bridge {

void revealFile(const std::filesystem::path& file) {
    if (auto* const item = ILCreateFromPathW(file.c_str())) {
        SHOpenFolderAndSelectItems(item, 0, nullptr, 0);
        ILFree(item);
    }
}

std::string hostProgram() {
    wchar_t path[MAX_PATH]{};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    return std::filesystem::path(path).stem().u8string();
}

} // namespace bridge
