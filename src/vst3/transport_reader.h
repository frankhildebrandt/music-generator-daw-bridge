#pragma once

#include "panel/transport.h"

#include <pluginterfaces/vst/ivstprocesscontext.h>

namespace bridge {

/// Audio thread: keep the values of the current block for the panel.
void readTransport(const Steinberg::Vst::ProcessContext& context, Transport& transport) noexcept;

} // namespace bridge
