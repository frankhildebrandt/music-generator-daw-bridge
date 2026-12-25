#pragma once

#include <httplib.h>
#include <nlohmann/json.hpp>

#include <atomic>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>

/// Speaks the app's MCP protocol without making music, so no test touches the real app or the GPU.
class FakeApp {
public:
    FakeApp();
    ~FakeApp();

    /// The client configuration as the app copies it.
    std::string configuration(const std::string& token = kToken) const;
    nlohmann::json lastSong();

    static constexpr auto kToken = "test-token-0123456789-0123456789-01";

    std::filesystem::path songFile;
    nlohmann::json capabilities;
    std::atomic<int> pollsUntilDone{2};
    std::atomic<int> brokenPolls{0};
    std::atomic<bool> failSong{false};
    std::atomic<bool> cancelled{false};

private:
    void answer(const httplib::Request& request, httplib::Response& response);
    nlohmann::json call(const std::string& tool, const nlohmann::json& arguments);
    nlohmann::json song();

    httplib::Server server_;
    int port_ = 0;
    std::thread thread_;
    std::mutex mutex_;
    nlohmann::json lastSong_;
    int polls_ = 0;
};

/// Write a stereo 16-bit WAV with one constant value.
void writeWav(const std::filesystem::path& file, int sampleRate, int frames, float value);
