#include "check.h"
#include "fake_app.h"
#include "temp_folder.h"

#include "app/session.h"

using namespace bridge;

namespace {

SongRequest request() {
    SongRequest result;
    result.prompt = "Bass";
    result.title = "Refrain: Teil 1/2";
    result.seconds = 20;
    result.bpm = 120;
    return result;
}

/// Wait until the session is idle again, five seconds at most.
SessionState settle(const Session& session) {
    for (int step = 0; step < 500 && session.state().busy; ++step)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    return session.state();
}

struct Setup {
    TempFolder folder;
    FakeApp app;
    Session session{{folder / "settings", folder / "songs"}};

    Setup() {
        app.songFile = folder / "original.wav";
        writeWav(app.songFile, 48000, 480, 0.5f);
    }
};

} // namespace

TEST("generates a song and collects a copy each time") {
    Setup setup;
    setup.session.connect(setup.app.configuration());
    for (const auto* const name : {"Refrain  Teil 1 2.wav", "Refrain  Teil 1 2 2.wav"}) {
        setup.session.generate(request(), {"clip-7", 1.5, 20});
        const auto state = settle(setup.session);
        CHECK(!state.failed && state.connected && state.model == "ACE-Step Test");
        const auto songs = setup.session.takeFinished();
        CHECK(songs.size() == 1);
        CHECK(songs.at(0).modification == "clip-7" && songs.at(0).take.start == 1.5);
        CHECK(songs.at(0).take.file.filename() == name);
        CHECK(std::filesystem::file_size(songs.at(0).take.file) == std::filesystem::file_size(setup.app.songFile));
    }
    CHECK(setup.app.lastSong()["duration"] == 20);
} END_TEST

TEST("survives short connection problems") {
    Setup setup;
    setup.app.brokenPolls = 2;
    setup.session.connect(setup.app.configuration());
    setup.session.generate(request(), {});
    CHECK(!settle(setup.session).failed);
    CHECK(setup.session.takeFinished().size() == 1);
} END_TEST

TEST("cancels the job in the app") {
    Setup setup;
    setup.app.pollsUntilDone = 100000;
    setup.session.connect(setup.app.configuration());
    setup.session.generate(request(), {});
    std::this_thread::sleep_for(std::chrono::milliseconds(150));
    setup.session.cancel();
    CHECK(settle(setup.session).message == "Abgebrochen");
    CHECK(setup.app.cancelled);
    CHECK(setup.session.takeFinished().empty());
} END_TEST

TEST("passes on the reason of the app") {
    Setup setup;
    setup.app.failSong = true;
    setup.session.connect(setup.app.configuration());
    setup.session.generate(request(), {});
    const auto state = settle(setup.session);
    CHECK(state.failed && state.message == "Zu wenig Speicher");
} END_TEST

TEST("explains a wrong key without showing it") {
    Setup setup;
    setup.session.connect(setup.app.configuration("wrong-key"));
    setup.session.generate(request(), {});
    const auto state = settle(setup.session);
    CHECK(state.failed && !state.connected && !state.message.empty());
    CHECK(state.message.find("wrong-key") == std::string::npos);
} END_TEST

TEST("explains a missing song file") {
    Setup setup;
    setup.app.songFile = setup.folder / "gone.wav";
    setup.session.connect(setup.app.configuration());
    setup.session.generate(request(), {});
    CHECK(settle(setup.session).failed);
} END_TEST

TEST("needs no connection to be created and closes during a job") {
    Setup setup;
    CHECK(!setup.session.state().configured);
    setup.app.pollsUntilDone = 100000;
    setup.session.connect(setup.app.configuration());
    setup.session.generate(request(), {});
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
} END_TEST
