#include "ara/bridge_source.h"

namespace bridge {

/// A copy that was read before the DAW closed its access stays usable.
std::shared_ptr<const AudioClip> BridgeSource::audio() {
    if (audio_ || !isSampleAccessEnabled())
        return audio_;
    auto clip = std::make_shared<AudioClip>();
    clip->sampleRate = getSampleRate();
    clip->channels.assign(static_cast<size_t>(getChannelCount()),
                          std::vector<float>(static_cast<size_t>(getSampleCount())));
    std::vector<void*> buffers;
    for (auto& channel : clip->channels)
        buffers.push_back(channel.data());
    ARA::PlugIn::HostAudioReader reader(this);
    readFailed_ = !reader.readAudioSamples(0, getSampleCount(), buffers.data());
    if (!readFailed_)
        audio_ = std::move(clip);
    return audio_;
}

} // namespace bridge
