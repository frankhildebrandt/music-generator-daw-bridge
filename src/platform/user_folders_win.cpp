#include "platform/user_folders.h"

#include <ShlObj.h>

namespace bridge {
namespace {

std::filesystem::path userFolder(REFKNOWNFOLDERID kind) {
    PWSTR text = nullptr;
    SHGetKnownFolderPath(kind, 0, nullptr, &text);
    const std::filesystem::path folder = text ? text : L"";
    CoTaskMemFree(text);
    return folder;
}

} // namespace

Folders userFolders() {
    return {userFolder(FOLDERID_LocalAppData) / "MusicGeneratorDAW",
            userFolder(FOLDERID_Music) / "Music Generator DAW Bridge"};
}

} // namespace bridge
