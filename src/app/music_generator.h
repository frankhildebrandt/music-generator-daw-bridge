#pragma once

#include "app/mcp_client.h"
#include "app/song_request.h"

#include <string>

namespace bridge {

struct SongStatus {
    enum class Phase { Waiting, Running, Done, Failed };
    Phase phase = Phase::Waiting;
    int percent = 0;
    std::string file;
    std::string message;
};

/// The few app functions the bridge needs, on top of MCP. Blocking, worker thread only.
class MusicGenerator {
public:
    explicit MusicGenerator(Connection connection) : client_(std::move(connection)) {}

    /// Read the active model and its limits.
    Model activeModel();
    /// Queue one song and return its id.
    std::string start(const nlohmann::json& arguments);
    /// Read the state of a song, waiting briefly for its end.
    SongStatus status(const std::string& song);
    void cancel(const std::string& song);
    void abort() { client_.abort(); }

private:
    McpClient client_;
};

} // namespace bridge
