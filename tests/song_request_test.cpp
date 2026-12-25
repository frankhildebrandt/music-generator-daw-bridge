#include "check.h"

#include "app/song_request.h"

using namespace bridge;
using nlohmann::json;

namespace {

Model model(json capabilities) {
    Model result;
    result.selection = {{"provider", "test"}};
    result.capabilities = std::move(capabilities);
    return result;
}

SongRequest request() {
    SongRequest result;
    result.prompt = "Bass";
    result.title = "Refrain";
    result.seconds = 12.2;
    result.bpm = 121.6;
    result.meter = Meter{3, 4};
    result.key = "A minor";
    return result;
}

} // namespace

TEST("passes on everything the model accepts") {
    const auto arguments = songArguments(
        request(), model({{"min_duration", 10}, {"max_duration", 240}, {"bpm", true}, {"advanced", true},
                          {"instrumental", true}}));
    CHECK(arguments["bpm"] == 122);
    CHECK(arguments["keyscale"] == "A minor");
    CHECK(arguments["timesignature"] == "3");
    CHECK(arguments["duration"] == 13);
    CHECK(arguments["instrumental"] == true);
    CHECK(arguments["variants"] == 1);
} END_TEST

TEST("leaves out what the model does not accept") {
    const auto arguments = songArguments(request(), model({{"min_duration", 30}, {"max_duration", 60}}));
    CHECK(arguments["duration"] == 30);
    for (const auto* const key : {"bpm", "keyscale", "timesignature", "instrumental", "flash"})
        CHECK(!arguments.contains(key));
} END_TEST

TEST("sends no empty group for values the DAW did not share") {
    auto plain = request();
    plain.bpm.reset();
    plain.meter.reset();
    plain.key.clear();
    CHECK(!songArguments(plain, model({{"flash_options", true}})).contains("flash"));
    CHECK(songArguments(request(), model({{"flash_options", true}}))["flash"]["timesignature"] == "3");
} END_TEST

TEST("counts bars for short-clip models") {
    auto wanted = request();
    wanted.bpm = 120;
    CHECK(songArguments(wanted, model({{"bpm", true}, {"bars", {4, 8, 16}}}))["bars"] == 8);
    wanted.bpm.reset();
    CHECK(!problemOf([&] { songArguments(wanted, model({{"bars", {4, 8}}})); }).empty());
} END_TEST

TEST("explains why a model cannot be used") {
    CHECK(!problemOf([] { songArguments(request(), model({{"output_kind", "midi"}})); }).empty());
    CHECK(!problemOf([] { songArguments(request(), model({{"reference_audio", true}})); }).empty());
    CHECK(!problemOf([] { songArguments({}, model(json::object())); }).empty());
} END_TEST
