#include "ara/music_reader.h"

#include <ARA_Library/Utilities/ARAPitchInterpretation.h>
#include <ARA_Library/Utilities/ARATimelineConversion.h>

#include <array>
#include <cmath>

namespace bridge {
namespace {

using ARA::PlugIn::HostContentReader;
using ARA::PlugIn::MusicalContext;
using TempoReader = HostContentReader<ARA::kARAContentTypeTempoEntries>;
using MeterReader = HostContentReader<ARA::kARAContentTypeBarSignatures>;
using KeyReader = HostContentReader<ARA::kARAContentTypeKeySignatures>;
using ChordReader = HostContentReader<ARA::kARAContentTypeSheetChords>;

constexpr int kMostChords = 12;
constexpr double kTolerance = 1e-6;

/// The last entry at or before a position, or the first one if all come later.
template <typename Reader>
auto entryAt(const Reader& reader, double quarter) {
    auto current = reader.begin();
    for (auto entry = reader.begin(); entry != reader.end(); ++entry)
        if (entry->position <= quarter + kTolerance)
            current = entry;
    return current;
}

/// The app names keys with sharps. ARA counts the root in fifths from C.
std::string appKey(const ARA::ARAContentKeySignature& key) {
    static constexpr std::array<const char*, 12> kNotes{"C",  "C#", "D",  "D#", "E",  "F",
                                                        "F#", "G",  "G#", "A",  "A#", "B"};
    using Interpreter = ARA::KeySignatureInterpreter;
    const auto mode = Interpreter::getScaleMode(key);
    if (mode != Interpreter::kIonian && mode != Interpreter::kAeolian)
        return {};
    const int pitch = ((key.root * 7) % 12 + 12) % 12;
    return std::string(kNotes[static_cast<size_t>(pitch)]) + (mode == Interpreter::kIonian ? " major" : " minor");
}

std::string shownKey(const ARA::ARAContentKeySignature& key) {
    if (key.name && *key.name)
        return key.name;
    return ARA::KeySignatureInterpreter(true).getNameForKeySignature(key);
}

std::string chordsBetween(const ChordReader& reader, double begin, double end) {
    const ARA::ChordInterpreter interpreter(true);
    std::string names;
    int count = 0;
    for (auto chord = reader.begin(); chord != reader.end(); ++chord) {
        const auto next = std::next(chord);
        const bool over = next != reader.end() && next->position <= begin + kTolerance;
        if (over || chord->position >= end - kTolerance || ARA::ChordInterpreter::isNoChord(*chord))
            continue;
        if (++count > kMostChords)
            return names + " …";
        names += (names.empty() ? "" : " ") +
                 (chord->name && *chord->name ? std::string(chord->name) : interpreter.getNameForChord(*chord));
    }
    return names;
}

template <typename Reader>
std::string reportLine(const char* label, const MusicalContext& context) {
    const Reader reader(&context);
    return std::string("  ") + label + ": " +
           (reader ? "ja, " + std::to_string(reader.getEventCount()) + " Einträge" : "nein") + "\n";
}

} // namespace

void readMusic(const MusicalContext& context, double begin, double end, HostView& view) {
    const TempoReader tempo(&context);
    if (!tempo || tempo.getEventCount() < 2)
        return; // Everything else is placed in quarter notes and needs the tempo map.
    const ARA::TempoConverter<TempoReader> converter(tempo);
    const double first = converter.getQuarterForTime(begin);
    const double last = converter.getQuarterForTime(end);
    if (end > begin)
        view.bpm = (last - first) * 60.0 / (end - begin);

    if (const MeterReader meters(&context); meters && meters.getEventCount() > 0) {
        const auto meter = entryAt(meters, first);
        view.meter = Meter{meter->numerator, meter->denominator};
    }
    if (const KeyReader keys(&context); keys && keys.getEventCount() > 0) {
        const auto key = entryAt(keys, first);
        view.key = shownKey(*key);
        view.appKey = appKey(*key);
    }
    if (const ChordReader chords(&context); chords)
        view.chords = chordsBetween(chords, first, last);
}

std::string reportMusic(const MusicalContext& context) {
    return reportLine<TempoReader>("Tempo", context) + reportLine<MeterReader>("Taktart", context) +
           reportLine<KeyReader>("Tonart", context) + reportLine<ChordReader>("Akkorde", context);
}

} // namespace bridge
