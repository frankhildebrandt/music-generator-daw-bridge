#pragma once

#include <cstdint>
#include <vector>

namespace bridge {

/// Reads audio between its samples for playback at another sample rate. Reading is safe on the audio thread.
class SincInterpolator {
public:
    /// `step` is the number of source samples per output sample.
    explicit SincInterpolator(double step);

    float at(const std::vector<float>& samples, double position) const noexcept;

private:
    int taps_;
    std::vector<float> table_;
};

} // namespace bridge
