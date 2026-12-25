#pragma once

#include "app/connection.h"
#include "app/music_generator.h"
#include "app/take.h"

#include <atomic>
#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

namespace bridge {

/// Folders of the bridge, replaceable in tests.
struct Folders {
    std::filesystem::path settings;
    std::filesystem::path songs;
};

/// What the panel shows about the app and the running job.
struct SessionState {
    bool configured = false;
    bool connected = false;
    bool busy = false;
    bool failed = false;
    int percent = 0;
    std::string model;
    std::string message;
};

/// Which clip a song was made for. Empty without ARA.
struct Target {
    std::string modification;
    double start = 0;
    double seconds = 0;
};

struct FinishedSong {
    Take take;
    std::string modification;
};

/// Talks to the app on its own thread. All functions return at once; never call them from the audio thread.
class Session {
public:
    explicit Session(Folders folders);
    ~Session();

    /// Check and store a copied client configuration. Throws `UserError`.
    void connect(std::string_view clientConfiguration);
    void refresh();
    void generate(SongRequest request, Target target);
    void cancel() { cancelled_ = true; }

    SessionState state() const;
    /// Hand over the songs that were finished since the last call.
    std::vector<FinishedSong> takeFinished();

private:
    using Job = std::function<void(MusicGenerator&)>;

    void enqueue(Job job);
    void work();
    void run(const Job& job);
    void runGeneration(MusicGenerator& app, const SongRequest& request, const Target& target);
    std::string waitForSong(MusicGenerator& app, const std::string& song);
    SongStatus readStatus(MusicGenerator& app, const std::string& song);
    void pause(std::chrono::milliseconds time);
    void change(const std::function<void(SessionState&)>& edit);

    const ConnectionStore store_;
    const std::filesystem::path songs_;

    mutable std::mutex mutex_;
    std::condition_variable wake_;
    std::deque<Job> jobs_;
    std::shared_ptr<MusicGenerator> app_;
    SessionState state_;
    std::vector<FinishedSong> finished_;
    bool stopping_ = false;
    std::atomic<bool> cancelled_{false};
    std::thread worker_;
};

} // namespace bridge
