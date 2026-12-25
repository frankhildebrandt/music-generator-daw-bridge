#pragma once

#include "audio/playback_plan.h"
#include "audio/realtime_slot.h"

#include <ARA_Library/PlugIn/ARAPlug.h>

namespace bridge {

/// Plays the clips that the DAW assigned to one plug-in instance.
class BridgeRenderer : public ARA::PlugIn::PlaybackRenderer {
public:
    using PlaybackRenderer::PlaybackRenderer;

    void prepare(double sampleRate);
    /// Rebuild the plan from the current clips and takes. Main thread.
    void rebuild();
    /// Audio thread: fill the buffers with the clips at this song position.
    void render(float* const* output, int channels, int64_t position, int count, bool playing) noexcept;

protected:
    void didAddPlaybackRegion(ARA::PlugIn::PlaybackRegion*) noexcept override { rebuild(); }
    void didRemovePlaybackRegion(ARA::PlugIn::PlaybackRegion*) noexcept override { rebuild(); }

private:
    double sampleRate_ = 0;
    RealtimeSlot<PlaybackPlan> plan_;
};

} // namespace bridge
