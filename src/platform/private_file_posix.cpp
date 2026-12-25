#include "platform/private_file.h"

#include "app/user_error.h"

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace bridge {
namespace {

bool writeAll(int descriptor, std::string_view content) {
    while (!content.empty()) {
        const auto written = ::write(descriptor, content.data(), content.size());
        if (written <= 0)
            return false;
        content.remove_prefix(static_cast<size_t>(written));
    }
    return true;
}

} // namespace

void writePrivateFile(const std::filesystem::path& file, std::string_view content) {
    namespace fs = std::filesystem;
    std::error_code error;
    fs::create_directories(file.parent_path(), error);
    fs::permissions(file.parent_path(), fs::perms::owner_all, error);

    auto temporary = file;
    temporary += ".tmp";
    fs::remove(temporary, error);
    const int descriptor = ::open(temporary.c_str(), O_CREAT | O_EXCL | O_WRONLY, S_IRUSR | S_IWUSR);
    const bool written = descriptor >= 0 && writeAll(descriptor, content);
    if (descriptor >= 0)
        ::close(descriptor);
    if (written)
        fs::rename(temporary, file, error);
    if (!written || error)
        throw UserError("Die Verbindung konnte nicht gespeichert werden.");
}

} // namespace bridge
