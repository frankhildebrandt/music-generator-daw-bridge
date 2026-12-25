#include "check.h"
#include "fake_app.h"
#include "temp_folder.h"

#include "audio/playback_plan.h"
#include "audio/realtime_slot.h"
#include "audio/wav_file.h"

#include <cmath>

using namespace bridge;

namespace {

std::shared_ptr<AudioClip> sine(double sampleRate, double frequency, int channels) {
    auto clip = std::make_shared<AudioClip>();
    clip->sampleRate = sampleRate;
    clip->channels.assign(static_cast<size_t>(channels), {});
    for (auto& channel : clip->channels)
        for (int frame = 0; frame < static_cast<int>(sampleRate); ++frame)
            channel.push_back(static_cast<float>(std::sin(2 * M_PI * frequency * frame / sampleRate)));
    return clip;
}

std::vector<float> render(const PlaybackPlan& plan, int64_t position, int count) {
    std::vector<float> left(static_cast<size_t>(count)), right(left);
    float* const output[]{left.data(), right.data()};
    plan.render(output, 2, position, count);
    CHECK(left == right);
    return left;
}

} // namespace

TEST("reads WAV files and refuses others") {
    const TempFolder folder;
    writeWav(folder / "a.wav", 48000, 100, 0.5f);
    const auto clip = readWav(folder / "a.wav");
    CHECK(clip.sampleRate == 48000 && clip.channels.size() == 2 && clip.frames() == 100);
    CHECK(std::abs(clip.channels[1][99] - 0.5f) < 1e-4);
    CHECK(!problemOf([&] { readWav(folder / "missing.wav"); }).empty());
} END_TEST

TEST("plays a part of a clip sample by sample at the same rate") {
    const auto clip = sine(48000, 440, 2);
    PlaybackPlan plan(48000);
    plan.add(clip, 0.25, 1.0, 1.5);
    const auto sound = render(plan, 47990, 20);
    CHECK(sound[9] == 0.0f);
    CHECK(sound[10] == clip->channels[0][12000]);
    CHECK(sound[19] == clip->channels[0][12009]);
    CHECK(render(plan, 72000, 1)[0] == 0.0f);
} END_TEST

TEST("resamples a mono clip accurately across block borders") {
    const auto clip = sine(44100, 1000, 1);
    PlaybackPlan plan(48000);
    plan.add(clip, 0, 0, 1);
    double worst = 0;
    for (int64_t position = 4800; position < 9600; position += 160) {
        const auto sound = render(plan, position, 160);
        for (int64_t index = 0; index < 160; ++index)
            worst = std::max(worst, std::abs(sound[static_cast<size_t>(index)] -
                                             std::sin(2 * M_PI * 1000 * static_cast<double>(position + index) / 48000)));
    }
    CHECK(worst < 1e-3);
} END_TEST

TEST("replaces the plan while another thread reads it") {
    RealtimeSlot<std::vector<int>> slot;
    std::atomic<bool> running{true};
    std::atomic<int> wrong{0};
    std::thread reader([&] {
        while (running)
            slot.read([&](const std::vector<int>& values) { wrong += values.front() != values.back(); });
    });
    for (int round = 0; round < 2000; ++round)
        slot.publish(std::make_unique<std::vector<int>>(64, round));
    running = false;
    reader.join();
    CHECK(wrong == 0);
} END_TEST
