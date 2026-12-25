#include "audio/playback_plan.h"

#include <algorithm>
#include <cmath>

namespace bridge {

void PlaybackPlan::add(std::shared_ptr<const AudioClip> clip, double clipTime, double songBegin, double songEnd) {
    const auto begin = std::llround(songBegin * sampleRate_);
    const auto end = std::llround(songEnd * sampleRate_);
    if (!clip || clip->channels.empty() || end <= begin)
        return;
    const double step = clip->sampleRate / sampleRate_;
    if (step == 1.0) {
        const auto position = static_cast<double>(std::llround(clipTime * sampleRate_));
        parts_.push_back({std::move(clip), nullptr, step, position, begin, end});
        return;
    }
    const auto known = std::find_if(parts_.begin(), parts_.end(),
                                    [&](const Part& part) { return part.interpolator && part.step == step; });
    auto interpolator = known != parts_.end() ? known->interpolator : std::make_shared<SincInterpolator>(step);
    parts_.push_back({std::move(clip), std::move(interpolator), step, clipTime * sampleRate_ * step, begin, end});
}

float PlaybackPlan::Part::sample(size_t channel, double position) const noexcept {
    const auto& samples = clip->channels[channel];
    if (interpolator)
        return interpolator->at(samples, position);
    const auto index = static_cast<int64_t>(position);
    return index >= 0 && index < static_cast<int64_t>(samples.size()) ? samples[static_cast<size_t>(index)] : 0.0f;
}

float PlaybackPlan::Part::mixed(double position) const noexcept {
    float sum = 0;
    for (size_t channel = 0; channel < clip->channels.size(); ++channel)
        sum += sample(channel, position);
    return sum / static_cast<float>(clip->channels.size());
}

/// Equal layouts copy channel by channel, everything else plays the mono mix on all outputs.
void PlaybackPlan::render(float* const* output, int channels, int64_t position, int count) const noexcept {
    for (const auto& part : parts_) {
        const auto begin = std::max(part.begin, position);
        const auto end = std::min(part.end, position + count);
        const bool sameLayout = part.clip->channels.size() == static_cast<size_t>(channels);
        for (auto time = begin; time < end; ++time) {
            const double source = part.clipPosition + static_cast<double>(time - part.begin) * part.step;
            const auto index = time - position;
            const float mono = sameLayout ? 0.0f : part.mixed(source);
            for (int channel = 0; channel < channels; ++channel)
                output[channel][index] += sameLayout ? part.sample(static_cast<size_t>(channel), source) : mono;
        }
    }
}

} // namespace bridge
