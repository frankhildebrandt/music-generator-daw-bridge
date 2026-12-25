#pragma once

#include <cstdint>
#include <vector>

namespace bridge {

/// Decoded audio in memory, one vector per channel.
struct AudioClip {
    double sampleRate = 0;
    std::vector<std::vector<float>> channels;

    int64_t frames() const { return channels.empty() ? 0 : static_cast<int64_t>(channels.front().size()); }
};

} // namespace bridge
