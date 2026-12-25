#include "ara_fixture.h"
#include "check.h"
#include "desktop_stub.h"
#include "fake_app.h"

#include <ExamplesCommon/Archives/Archives.h>

#include <algorithm>
#include <cmath>

using namespace bridge;

namespace {

bool near(double a, double b) {
    return std::abs(a - b) < 1e-6;
}

bool silent(const std::vector<float>& sound) {
    return std::all_of(sound.begin(), sound.end(), [](float sample) { return sample == 0.0f; });
}

bool constant(const std::vector<float>& sound, float value) {
    return std::all_of(sound.begin(), sound.end(), [&](float sample) { return std::abs(sample - value) < 1e-3f; });
}

/// Let the fake app make a two-second song of a constant value for the current selection.
void generate(AraProject& project, FakeApp& app, float value) {
    app.songFile = testFolder() / "app-song.wav";
    writeWav(app.songFile, 48000, 96000, value);
    auto& session = project.workspace().session();
    session.connect(app.configuration());
    Form form;
    form.prompt = "Gitarre";
    project.workspace().generate(form);
    for (int step = 0; step < 500 && session.state().busy; ++step)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    CHECK(!session.state().failed);
    project.workspace().poll();
}

} // namespace

TEST("leaves everything empty that the DAW does not share") {
    AraProject project;
    project.select(project.first);
    const auto view = project.workspace().view();
    CHECK(view.track == "Gitarre" && view.clip == "Strophe");
    CHECK(near(*view.start, 2) && near(*view.seconds, 5));
    CHECK(!view.bpm && !view.meter && view.key.empty() && view.chords.empty());
} END_TEST

TEST("reads tempo, meter, key and chords at the selection") {
    AraProject project;
    project.shareMusic();
    const ARA::ARAContentTimeRange range{2, 2};
    project.select(project.first, &range);
    auto view = project.workspace().view();
    CHECK(near(*view.bpm, 120) && view.meter->numerator == 3 && view.meter->denominator == 4);
    CHECK(view.appKey == "A minor" && !view.key.empty());
    CHECK(view.chords == "Am F");
    project.select(project.second);
    view = project.workspace().view();
    CHECK(view.clip == "Refrain" && near(*view.bpm, 60));
    CHECK(view.chords == "F");
} END_TEST

TEST("offers its clips one after another without a selection") {
    AraProject project;
    CHECK(project.workspace().needsClipChoice());
    CHECK(project.workspace().view().clip == "Strophe");
    project.workspace().nextClip();
    CHECK(project.workspace().view().clip == "Refrain");
    project.select(project.first);
    CHECK(!project.workspace().needsClipChoice());
} END_TEST

TEST("plays the original until a song replaces the selected part") {
    AraProject project;
    const auto original = project.render(3 * 48000, 480);
    CHECK(!silent(original));
    CHECK(silent(project.render(48000, 480)));
    CHECK(silent(project.render(3 * 48000, 480, false)));

    FakeApp app;
    const ARA::ARAContentTimeRange range{3, 2};
    project.select(project.first, &range);
    generate(project, app, 0.25f);
    CHECK(constant(project.render(3 * 48000, 480), 0.25f));
    CHECK(constant(project.render(5 * 48000 - 480, 480), 0.25f));
    CHECK(!constant(project.render(5 * 48000, 480), 0.25f));
    CHECK(!silent(project.render(5 * 48000 + 480, 4800)));

    auto rows = project.workspace().takes();
    CHECK(rows.size() == 1 && rows[0].active && !rows[0].missing);
    project.workspace().choose(-1);
    CHECK(project.render(3 * 48000, 480) == original);
    project.workspace().choose(0);
    CHECK(constant(project.render(3 * 48000, 480), 0.25f));
} END_TEST

TEST("saves the songs with the project and shows missing files") {
    MemoryArchive archive(araFactory()->documentArchiveID);
    std::filesystem::path file;
    {
        AraProject project;
        FakeApp app;
        project.select(project.first);
        generate(project, app, 0.25f);
        file = project.workspace().takes().at(0).file;
        CHECK(project.controller().storeObjectsToArchive(&archive));
    }
    const std::string saved = archive;
    CHECK(saved.find(FakeApp::kToken) == std::string::npos);

    const auto reopen = [&](AraProject& project) {
        project.controller().beginEditing();
        const MemoryArchive copy(saved, araFactory()->documentArchiveID);
        CHECK(project.controller().restoreObjectsFromArchive(&copy));
        project.controller().endEditing();
        project.select(project.first);
    };
    {
        AraProject project;
        reopen(project);
        CHECK(project.workspace().takes().at(0).active);
        CHECK(constant(project.render(3 * 48000, 480), 0.25f));
    }
    std::filesystem::remove(file);
    AraProject project;
    const auto original = project.render(3 * 48000, 480);
    reopen(project);
    CHECK(project.workspace().takes().at(0).missing);
    CHECK(project.render(3 * 48000, 480) == original);
} END_TEST

TEST("keeps a song whose clip was deleted meanwhile") {
    AraProject project;
    project.select(nullptr);
    FakeApp app;
    app.songFile = testFolder() / "loose.wav";
    writeWav(app.songFile, 48000, 480, 0.1f);
    auto& session = project.workspace().session();
    session.connect(app.configuration());
    SongRequest request;
    request.prompt = "Bass";
    session.generate(request, {"deleted clip", 0, 1});
    for (int step = 0; step < 500 && session.state().busy; ++step)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    project.workspace().poll();
    MemoryArchive archive(araFactory()->documentArchiveID);
    CHECK(project.controller().storeObjectsToArchive(&archive));
    CHECK(static_cast<std::string>(archive).find("song-1") != std::string::npos);
} END_TEST

TEST("reports what the DAW shares without names, paths or keys") {
    AraProject project;
    project.shareMusic();
    project.select(project.first);
    const auto report = project.workspace().report();
    CHECK(report.find("Tempo: ja") != std::string::npos && report.find("Auswahl: ja") != std::string::npos);
    for (const auto* const secret : {"Gitarre", "Strophe", "Aufnahme", "/", "Bearer"})
        CHECK(report.find(secret) == std::string::npos);
    std::printf("%s\n", report.c_str());
} END_TEST
