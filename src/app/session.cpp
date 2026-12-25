#include "app/session.h"

#include "app/song_file.h"
#include "app/user_error.h"

#include <utility>

namespace bridge {
namespace {

constexpr auto kNotConfigured = "Noch nicht mit Music Generator verbunden.";
constexpr auto kCancelled = "Abgebrochen";
constexpr int kStatusAttempts = 5;
constexpr auto kRetryPause = std::chrono::milliseconds(500);

} // namespace

Session::Session(Folders folders)
    : store_(std::move(folders.settings)), songs_(std::move(folders.songs)) {
    state_.configured = store_.load().has_value();
}

/// A running song stays in the app's queue and library; only this side stops waiting for it.
Session::~Session() {
    {
        const std::lock_guard lock(mutex_);
        stopping_ = true;
        if (app_)
            app_->abort();
    }
    wake_.notify_all();
    if (worker_.joinable())
        worker_.join();
}

void Session::connect(std::string_view clientConfiguration) {
    store_.save(parseConnection(clientConfiguration));
    change([](SessionState& state) { state.configured = true; });
    refresh();
}

void Session::refresh() {
    enqueue([this](MusicGenerator& app) {
        change([](SessionState& state) { state.connected = false; });
        const auto model = app.activeModel();
        change([&](SessionState& state) {
            state.connected = true;
            state.model = model.name;
            state.message.clear();
        });
    });
}

void Session::generate(SongRequest request, Target target) {
    if (state().busy)
        return;
    cancelled_ = false;
    change([](SessionState& state) {
        state.busy = true;
        state.failed = false;
        state.percent = 0;
        state.message = "Auftrag an Music Generator …";
    });
    enqueue([this, request = std::move(request), target = std::move(target)](MusicGenerator& app) {
        runGeneration(app, request, target);
    });
}

SessionState Session::state() const {
    const std::lock_guard lock(mutex_);
    return state_;
}

std::vector<FinishedSong> Session::takeFinished() {
    const std::lock_guard lock(mutex_);
    return std::exchange(finished_, {});
}

void Session::change(const std::function<void(SessionState&)>& edit) {
    const std::lock_guard lock(mutex_);
    edit(state_);
}

/// The thread starts with the first job, so an unused plug-in instance costs none.
void Session::enqueue(Job job) {
    {
        const std::lock_guard lock(mutex_);
        jobs_.push_back(std::move(job));
        if (!worker_.joinable())
            worker_ = std::thread([this] { work(); });
    }
    wake_.notify_all();
}

void Session::work() {
    for (;;) {
        Job job;
        {
            std::unique_lock lock(mutex_);
            wake_.wait(lock, [this] { return stopping_ || !jobs_.empty(); });
            if (stopping_)
                return;
            job = std::move(jobs_.front());
            jobs_.pop_front();
        }
        run(job);
    }
}

/// Each job reads the connection again, so a new key reaches all open plug-in instances.
void Session::run(const Job& job) {
    std::string problem;
    try {
        const auto connection = store_.load();
        if (!connection)
            throw UserError(kNotConfigured);
        const auto app = std::make_shared<MusicGenerator>(*connection);
        {
            const std::lock_guard lock(mutex_);
            if (stopping_)
                return;
            state_.configured = true;
            app_ = app;
        }
        job(*app);
    } catch (const std::exception& error) {
        problem = error.what();
    }
    change([&](SessionState& state) {
        state.busy = state.busy && !jobs_.empty(); // A generation may have been queued behind a refresh.
        state.failed = !problem.empty();
        if (state.failed)
            state.message = problem;
    });
}

void Session::runGeneration(MusicGenerator& app, const SongRequest& request, const Target& target) {
    const auto model = app.activeModel();
    change([&](SessionState& state) {
        state.connected = true;
        state.model = model.name;
    });
    const auto arguments = songArguments(request, model);
    if (cancelled_)
        throw UserError(kCancelled);
    const auto song = app.start(arguments);
    const auto file = collectSong(std::filesystem::u8path(waitForSong(app, song)), songs_, request.title);

    const std::lock_guard lock(mutex_);
    finished_.push_back({{song, file.stem().u8string(), file, target.start, target.seconds}, target.modification});
    state_.percent = 100;
    state_.message = request.seconds > model.maximumSeconds()
                         ? "Fertig. Das Modell liefert höchstens " +
                               std::to_string(static_cast<int>(model.maximumSeconds())) + " Sekunden."
                         : "Fertig";
}

std::string Session::waitForSong(MusicGenerator& app, const std::string& song) {
    for (;;) {
        if (cancelled_) {
            app.cancel(song);
            throw UserError(kCancelled);
        }
        const auto status = readStatus(app, song);
        if (status.phase == SongStatus::Phase::Done)
            return status.file;
        if (status.phase == SongStatus::Phase::Failed)
            throw UserError(status.message);
        change([&](SessionState& state) {
            const bool waiting = status.phase == SongStatus::Phase::Waiting;
            state.percent = status.percent;
            state.message = waiting ? "Wartet in Music Generator …"
                                    : "Generiert … " + std::to_string(status.percent) + " %";
        });
    }
}

/// A short connection problem must not cost a song that the app is still making.
SongStatus Session::readStatus(MusicGenerator& app, const std::string& song) {
    for (int attempt = 1;; ++attempt) {
        try {
            return app.status(song);
        } catch (const UserError& error) {
            if (attempt == kStatusAttempts)
                throw UserError(std::string(error.what()) + " Der Song läuft dort womöglich weiter.");
        }
        pause(kRetryPause);
    }
}

void Session::pause(std::chrono::milliseconds time) {
    std::unique_lock lock(mutex_);
    wake_.wait_for(lock, time, [this] { return stopping_; });
    if (stopping_)
        throw UserError(kCancelled);
}

} // namespace bridge
