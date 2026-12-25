#include "app/song_request.h"

#include "app/user_error.h"

#include <algorithm>
#include <cmath>

namespace bridge {
namespace {

using nlohmann::json;

/// The app offers 2, 3, 4 and 6 beats per bar.
std::string meterForApp(const std::optional<Meter>& meter) {
    if (!meter)
        return {};
    const bool offered = (meter->denominator == 4 && meter->numerator >= 2 && meter->numerator <= 4) ||
                         (meter->numerator == 6 && meter->denominator == 8) ||
                         (meter->numerator == 2 && meter->denominator == 2);
    return offered ? std::to_string(meter->numerator) : std::string();
}

void rejectUnsupported(const SongRequest& request, const Model& model) {
    if (!model.available)
        throw UserError(model.unavailableReason.empty() ? "Das aktive Modell ist nicht verfügbar."
                                                        : model.unavailableReason);
    if (model.capabilities.value("output_kind", "audio") != "audio")
        throw UserError("Das aktive Modell erzeugt MIDI. Bitte in Music Generator ein Audiomodell wählen.");
    if (model.accepts("reference_audio"))
        throw UserError("Das aktive Modell braucht eine Aufnahme als Vorlage. Bitte ein anderes wählen.");
    if (model.accepts("lyrics_required") && !(request.instrumental && model.accepts("instrumental")))
        throw UserError("Das aktive Modell braucht einen Songtext. Bitte in Music Generator generieren.");
    if (request.prompt.empty() && request.style.empty())
        throw UserError("Bitte einen Prompt oder Stil eingeben.");
}

/// Short-clip models count 4/4 bars: take the first count that covers the wanted time.
int barsFor(double seconds, double bpm, const json& allowed) {
    int bars = 0;
    for (const auto& choice : allowed) {
        bars = choice.get<int>();
        if (bars * 240.0 / bpm >= seconds)
            break;
    }
    return bars;
}

void addMusic(json& arguments, const SongRequest& request, const Model& model) {
    const auto meter = meterForApp(request.meter);
    const bool flash = model.accepts("flash_options");
    const bool advanced = flash || model.accepts("advanced");
    auto music = json::object();
    if (request.bpm && (flash || model.accepts("bpm")))
        music["bpm"] = flash ? json(*request.bpm) : json(std::lround(*request.bpm));
    if (advanced && !request.key.empty())
        music["keyscale"] = request.key;
    if (advanced && !meter.empty())
        music["timesignature"] = meter;
    if (!flash)
        arguments.update(music);
    else if (!music.empty())
        arguments["flash"] = music;
}

} // namespace

bool Model::accepts(const char* capability) const {
    const auto found = capabilities.find(capability);
    return found != capabilities.end() && found->is_boolean() && found->get<bool>();
}

double Model::minimumSeconds() const {
    return capabilities.value("min_duration", 1.0);
}

double Model::maximumSeconds() const {
    return capabilities.value("max_duration", 600.0);
}

json songArguments(const SongRequest& request, const Model& model) {
    rejectUnsupported(request, model);
    json arguments{{"title", request.title}, {"variants", 1}, {"model_selection", model.selection}};
    if (!request.prompt.empty())
        arguments["prompt"] = request.prompt;
    if (!request.style.empty())
        arguments["style"] = request.style;
    if (model.accepts("instrumental"))
        arguments["instrumental"] = request.instrumental;
    addMusic(arguments, request, model);

    const auto bars = model.capabilities.find("bars");
    if (bars == model.capabilities.end() || !bars->is_array() || bars->empty()) {
        arguments["duration"] =
            std::clamp(std::ceil(request.seconds), model.minimumSeconds(), model.maximumSeconds());
        return arguments;
    }
    if (!request.bpm)
        throw UserError("Das aktive Modell braucht ein Tempo, die DAW liefert aber keines.");
    arguments["bars"] = barsFor(request.seconds, *request.bpm, *bars);
    return arguments;
}

} // namespace bridge
