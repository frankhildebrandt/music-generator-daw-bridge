#include "panel/transport.h"

#include "panel/text.h"

namespace bridge {

HostView Transport::view() const {
    HostView view;
    if (hasTempo && bpm > 0)
        view.bpm = bpm;
    if (hasMeter && numerator > 0 && denominator > 0)
        view.meter = Meter{numerator, denominator};
    if (hasCycle && view.bpm && cycleEnd > cycleStart) {
        view.start = cycleStart * 60.0 / *view.bpm;
        view.seconds = (cycleEnd - cycleStart) * 60.0 / *view.bpm;
    }
    return view;
}

std::string Transport::report() const {
    if (!seen)
        return "VST3-Transport: noch nichts empfangen (Wiedergabe einmal starten)\n";
    return "VST3-Transport:\n"
           "  Abtastrate: " + number(sampleRate) + " Hz\n"
           "  Tempo: " + (hasTempo ? "ja, " + number(bpm) + " BPM" : "nein") + "\n"
           "  Taktart: " + (hasMeter ? "ja, " + std::to_string(numerator) + "/" + std::to_string(denominator) : "nein") + "\n"
           "  Loop-Bereich: " + yesNo(hasCycle) + "\n"
           "  Akkord: " + yesNo(hasChord) + "\n";
}

} // namespace bridge
