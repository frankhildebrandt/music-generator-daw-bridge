#pragma once

#include "panel/workspace.h"

#include <atomic>
#include <cstdint>

namespace bridge {

/// The latest transport values of a VST3 host. Written by the audio thread, read by the panel.
struct Transport {
    std::atomic<bool> seen{false};
    std::atomic<bool> hasTempo{false};
    std::atomic<bool> hasMeter{false};
    std::atomic<bool> hasCycle{false};
    std::atomic<bool> hasChord{false};
    std::atomic<double> bpm{0};
    std::atomic<int> numerator{0};
    std::atomic<int> denominator{0};
    std::atomic<double> cycleStart{0}; ///< In quarter notes.
    std::atomic<double> cycleEnd{0};
    std::atomic<double> sampleRate{0};

    /// Tempo, meter and the loop range as the place for a new song.
    HostView view() const;
    std::string report() const;
};

} // namespace bridge
