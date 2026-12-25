#pragma once

#include "app/connection.h"

#include <nlohmann/json.hpp>

#include <atomic>
#include <chrono>
#include <memory>
#include <string>

namespace httplib {
class Client;
}

namespace bridge {

/// Minimal MCP client for Streamable HTTP. Calls block, so use it on a worker thread only.
class McpClient {
public:
    explicit McpClient(Connection connection);
    ~McpClient();

    /// Call a tool and return its structured result. Tool errors become `UserError`.
    nlohmann::json callTool(const std::string& name, nlohmann::json arguments,
                            std::chrono::seconds timeout = std::chrono::seconds(30));

    /// End a running request from another thread. The client is unusable afterwards.
    void abort();

private:
    nlohmann::json request(const std::string& method, nlohmann::json parameters);
    std::string post(const nlohmann::json& body);
    void initialize();

    Connection connection_;
    std::unique_ptr<httplib::Client> http_;
    std::string protocolVersion_;
    int nextId_ = 1;
    std::atomic<bool> aborted_{false};
};

} // namespace bridge
