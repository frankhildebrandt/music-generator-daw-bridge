#pragma once

#include "audio/audio_clip.h"

#include <ARA_Library/PlugIn/ARAPlug.h>

#include <memory>

namespace bridge {

/// The original audio of a clip, copied from the DAW when it first has to sound.
class BridgeSource : public ARA::PlugIn::AudioSource {
public:
    using AudioSource::AudioSource;

    /// Read the samples if the DAW currently allows it. Blocks, main thread only.
    std::shared_ptr<const AudioClip> audio();
    /// Forget the copy after the DAW changed the samples.
    void forgetAudio() { audio_.reset(); }
    bool readFailed() const { return readFailed_; }

private:
    std::shared_ptr<const AudioClip> audio_;
    bool readFailed_ = false;
};

} // namespace bridge
