#pragma once

#include "app/take.h"
#include "audio/audio_clip.h"

#include <memory>

namespace bridge {

/// A take together with its decoded audio, which is read when it first has to sound.
class LoadedTake {
public:
    explicit LoadedTake(Take take) : take_(std::move(take)) {}

    const Take& take() const { return take_; }
    bool missing() const { return !std::filesystem::exists(take_.file); }
    /// The audio, or nothing if the file is gone or unreadable. Reads the file, so not on the audio thread.
    std::shared_ptr<const AudioClip> audio();
    bool unreadable() const { return unreadable_; }

private:
    Take take_;
    std::shared_ptr<const AudioClip> audio_;
    bool unreadable_ = false;
};

} // namespace bridge
