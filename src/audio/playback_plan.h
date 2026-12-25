#pragma once

#include "audio/audio_clip.h"
#include "audio/sinc_interpolator.h"

#include <cstdint>
#include <memory>
#include <vector>

namespace bridge {

/// Everything the audio thread needs to play. Built once on the main thread, then only read.
class PlaybackPlan {
public:
    explicit PlaybackPlan(double sampleRate) : sampleRate_(sampleRate) {}

    /// Play `clip` from `clipTime` between two song times, all in seconds. A missing clip is silent.
    void add(std::shared_ptr<const AudioClip> clip, double clipTime, double songBegin, double songEnd);

    /// Add all parts that lie in this block to the output buffers. Does not allocate or lock.
    void render(float* const* output, int channels, int64_t position, int count) const noexcept;

private:
    struct Part {
        std::shared_ptr<const AudioClip> clip;
        std::shared_ptr<const SincInterpolator> interpolator; ///< Empty at equal sample rates.
        double step;
        double clipPosition;
        int64_t begin;
        int64_t end;

        float sample(size_t channel, double position) const noexcept;
        float mixed(double position) const noexcept;
    };

    double sampleRate_;
    std::vector<Part> parts_;
};

} // namespace bridge
