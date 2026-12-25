#include "vst3/transport_reader.h"

namespace bridge {

void readTransport(const Steinberg::Vst::ProcessContext& context, Transport& transport) noexcept {
    using Context = Steinberg::Vst::ProcessContext;
    const auto shares = [&](Steinberg::uint32 flag) { return (context.state & flag) != 0; };
    transport.sampleRate = context.sampleRate;
    transport.bpm = context.tempo;
    transport.numerator = context.timeSigNumerator;
    transport.denominator = context.timeSigDenominator;
    transport.cycleStart = context.cycleStartMusic;
    transport.cycleEnd = context.cycleEndMusic;
    transport.hasTempo = shares(Context::kTempoValid);
    transport.hasMeter = shares(Context::kTimeSigValid);
    transport.hasCycle = shares(Context::kCycleValid) && shares(Context::kCycleActive);
    transport.hasChord = shares(Context::kChordValid);
    transport.seen = true;
}

} // namespace bridge
