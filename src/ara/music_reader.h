#pragma once

#include "panel/workspace.h"

#include <ARA_Library/PlugIn/ARAPlug.h>

namespace bridge {

/// Fill in tempo, meter, key and chords for a span of song time, as far as the DAW shares them.
void readMusic(const ARA::PlugIn::MusicalContext& context, double begin, double end, HostView& view);

/// One line per kind of musical content: shared or not, and how many entries.
std::string reportMusic(const ARA::PlugIn::MusicalContext& context);

} // namespace bridge
