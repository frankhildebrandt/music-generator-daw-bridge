#include "desktop_stub.h"

#include "platform/desktop.h"
#include "platform/user_folders.h"

const TempFolder& testFolder() {
    static const TempFolder folder;
    return folder;
}

namespace bridge {

Folders userFolders() {
    return {testFolder() / "settings", testFolder() / "songs"};
}

void revealFile(const std::filesystem::path&) {}

std::string hostProgram() {
    return "Test-DAW 1.0";
}

} // namespace bridge
