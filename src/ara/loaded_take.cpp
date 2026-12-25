#include "ara/loaded_take.h"

#include "audio/wav_file.h"

namespace bridge {

std::shared_ptr<const AudioClip> LoadedTake::audio() {
    if (!audio_) {
        try {
            audio_ = std::make_shared<AudioClip>(readWav(take_.file));
            unreadable_ = false;
        } catch (const std::exception&) {
            unreadable_ = true;
        }
    }
    return audio_;
}

} // namespace bridge
