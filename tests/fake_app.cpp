#include "fake_app.h"

#include <fstream>

using nlohmann::json;

FakeApp::FakeApp()
    : capabilities({{"min_duration", 10}, {"max_duration", 240}, {"bpm", true}, {"advanced", true},
                    {"instrumental", true}, {"output_kind", "audio"}}) {
    server_.Post("/mcp", [this](const httplib::Request& request, httplib::Response& response) {
        answer(request, response);
    });
    port_ = server_.bind_to_any_port("127.0.0.1");
    thread_ = std::thread([this] { server_.listen_after_bind(); });
    server_.wait_until_ready();
}

FakeApp::~FakeApp() {
    server_.stop();
    thread_.join();
}

std::string FakeApp::configuration(const std::string& token) const {
    return json{{"mcpServers",
                 {{"music-generator",
                   {{"type", "http"},
                    {"url", "http://127.0.0.1:" + std::to_string(port_) + "/mcp"},
                    {"headers", {{"Authorization", "Bearer " + token}}}}}}}}
        .dump(2);
}

json FakeApp::lastSong() {
    const std::lock_guard lock(mutex_);
    return lastSong_;
}

void FakeApp::answer(const httplib::Request& request, httplib::Response& response) {
    if (request.get_header_value("Authorization") != std::string("Bearer ") + kToken) {
        response.status = 401;
        return;
    }
    const auto message = json::parse(request.body);
    if (!message.contains("id")) {
        response.status = 202;
        return;
    }
    json result;
    if (message["method"] == "initialize") {
        result = {{"protocolVersion", "2025-06-18"}, {"capabilities", json::object()},
                  {"serverInfo", {{"name", "fake"}, {"version", "1"}}}};
    } else {
        const auto& parameters = message["params"];
        if (parameters["name"] == "get_song" && brokenPolls > 0) {
            --brokenPolls;
            response.status = 500;
            return;
        }
        result = {{"content", json::array()}, {"isError", false},
                  {"structuredContent", {{"result", call(parameters["name"], parameters["arguments"])}}}};
    }
    response.set_content(json{{"jsonrpc", "2.0"}, {"id", message["id"]}, {"result", result}}.dump(),
                         "application/json");
}

json FakeApp::call(const std::string& tool, const json& arguments) {
    const json selection{{"provider", "ace"}, {"synthesis", "turbo"}, {"language", "small"}};
    if (tool == "get_context")
        return {{"status", {{"ready", true}}}, {"policy", {{"capabilities", capabilities}}}};
    if (tool == "list_models")
        return {{"selection", selection},
                {"profiles", {{{"name", "ACE-Step Test"}, {"selection", selection}, {"available", true}}}}};
    if (tool == "cancel_job") {
        cancelled = true;
        return json::object();
    }
    if (tool == "generate_music") {
        const std::lock_guard lock(mutex_);
        lastSong_ = arguments;
        polls_ = 0;
        return {{"ids", {"song-1"}}};
    }
    return song();
}

json FakeApp::song() {
    const std::lock_guard lock(mutex_);
    if (cancelled)
        return {{"id", "song-1"}, {"status", "cancelled"}};
    if (failSong)
        return {{"id", "song-1"}, {"status", "error"}, {"message", "Zu wenig Speicher"}};
    if (polls_++ < pollsUntilDone) {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        return {{"id", "song-1"}, {"status", "running"}, {"progress", {{"overall_percent", 40}}}};
    }
    return {{"id", "song-1"}, {"status", "done"}, {"path", songFile.u8string()}, {"audio_missing", false}};
}

void writeWav(const std::filesystem::path& file, int sampleRate, int frames, float value) {
    std::ofstream stream(file, std::ios::binary);
    const auto put = [&](uint32_t number, int bytes) {
        for (int byte = 0; byte < bytes; ++byte)
            stream.put(static_cast<char>(number >> (8 * byte)));
    };
    const auto size = static_cast<uint32_t>(frames * 4);
    stream << "RIFF";
    put(36 + size, 4);
    stream << "WAVEfmt ";
    put(16, 4);
    put(1, 2);
    put(2, 2);
    put(static_cast<uint32_t>(sampleRate), 4);
    put(static_cast<uint32_t>(sampleRate) * 4, 4);
    put(4, 2);
    put(16, 2);
    stream << "data";
    put(size, 4);
    for (int sample = 0; sample < frames * 2; ++sample)
        put(static_cast<uint32_t>(static_cast<int16_t>(value * 32768.0f)), 2);
}
