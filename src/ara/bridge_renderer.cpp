#include "ara/bridge_renderer.h"

#include "ara/bridge_modification.h"
#include "ara/bridge_source.h"

#include <algorithm>

namespace bridge {
namespace {

/// The active take covers its own part of the clip, the original plays around it.
void addClip(PlaybackPlan& plan, const ARA::PlugIn::PlaybackRegion& region) {
    auto& modification = *region.getAudioModification<BridgeModification>();
    auto& source = *modification.getAudioSource<BridgeSource>();
    const double begin = region.getStartInAudioModificationTime();
    const double end = begin + region.getDurationInPlaybackTime();
    const double toSong = region.getStartInPlaybackTime() - begin;

    const auto active = modification.activeTake();
    const auto replacement = active ? active->audio() : nullptr;
    if (!replacement) {
        plan.add(source.audio(), begin, begin + toSong, end + toSong);
        return;
    }
    const auto& take = active->take();
    const double from = std::clamp(take.start, begin, end);
    const double to = std::clamp(take.start + take.seconds, from, end);
    plan.add(replacement, from - take.start, from + toSong, to + toSong);
    if (from == begin && to == end)
        return;
    const auto original = source.audio();
    plan.add(original, begin, begin + toSong, from + toSong);
    plan.add(original, to, to + toSong, end + toSong);
}

} // namespace

void BridgeRenderer::prepare(double sampleRate) {
    sampleRate_ = sampleRate;
    rebuild();
}

void BridgeRenderer::rebuild() {
    if (sampleRate_ <= 0)
        return;
    auto plan = std::make_unique<PlaybackPlan>(sampleRate_);
    for (const auto* const region : getPlaybackRegions())
        addClip(*plan, *region);
    plan_.publish(std::move(plan));
}

void BridgeRenderer::render(float* const* output, int channels, int64_t position, int count,
                            bool playing) noexcept {
    for (int channel = 0; channel < channels; ++channel)
        std::fill_n(output[channel], count, 0.0f);
    if (playing)
        plan_.read([&](const PlaybackPlan& plan) { plan.render(output, channels, position, count); });
}

} // namespace bridge
