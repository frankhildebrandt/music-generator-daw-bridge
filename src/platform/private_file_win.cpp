#include "platform/private_file.h"

#include "app/user_error.h"

#include <fstream>

namespace bridge {

/// The profile folder of a Windows user is closed to other users by default.
void writePrivateFile(const std::filesystem::path& file, std::string_view content) {
    std::error_code error;
    std::filesystem::create_directories(file.parent_path(), error);
    auto temporary = file;
    temporary += ".tmp";
    {
        std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
        stream << content;
        if (!stream.flush())
            throw UserError("Die Verbindung konnte nicht gespeichert werden.");
    }
    std::filesystem::rename(temporary, file, error);
    if (error)
        throw UserError("Die Verbindung konnte nicht gespeichert werden.");
}

} // namespace bridge
