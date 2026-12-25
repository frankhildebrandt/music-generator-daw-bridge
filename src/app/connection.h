#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace bridge {

/// Where the running app listens and the secret that opens it.
struct Connection {
    std::string host;
    int port = 0;
    std::string path;
    std::string authorization;
};

/// Read the client configuration copied from the app. Accepts loopback HTTP addresses only.
Connection parseConnection(std::string_view clientConfiguration);

/// Keeps the connection in a file that only the current user can read.
class ConnectionStore {
public:
    explicit ConnectionStore(std::filesystem::path directory);

    std::optional<Connection> load() const;
    void save(const Connection& connection) const;

private:
    std::filesystem::path file_;
};

} // namespace bridge
