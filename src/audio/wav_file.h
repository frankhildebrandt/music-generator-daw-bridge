#pragma once

#include "audio/audio_clip.h"

#include <filesystem>

namespace bridge {

/// Decode a PCM or float WAV file. Throws `UserError` for anything else.
AudioClip readWav(const std::filesystem::path& file);

} // namespace bridge
