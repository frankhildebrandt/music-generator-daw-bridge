#include "app/music_generator.h"

#include "app/user_error.h"

namespace bridge {
namespace {

using nlohmann::json;

constexpr int kWaitSeconds = 2;

/// Missing and null values both read as an empty text.
std::string textAt(const json& object, const char* key) {
    const auto found = object.find(key);
    return found != object.end() && found->is_string() ? found->get<std::string>() : std::string();
}

bool sameSelection(const json& a, const json& b) {
    return textAt(a, "provider") == textAt(b, "provider") && textAt(a, "synthesis") == textAt(b, "synthesis") &&
           textAt(a, "language") == textAt(b, "language");
}

SongStatus finished(const json& song) {
    const auto file = textAt(song, "path");
    if (file.empty() || song.value("audio_missing", false))
        return {SongStatus::Phase::Failed, 100, {}, "Der Song ist fertig, aber seine Datei fehlt."};
    return {SongStatus::Phase::Done, 100, file, {}};
}

} // namespace

Model MusicGenerator::activeModel() {
    const auto status = client_.callTool("get_context", {{"sections", {"status"}}}).value("status", json::object());
    if (!status.value("ready", true))
        throw UserError("Music Generator ist noch nicht eingerichtet. Bitte dort zuerst ein Modell installieren.");

    const auto models = client_.callTool("list_models", {{"view", "installed"}});
    Model model;
    model.selection = models.value("selection", json::object());
    for (const auto& profile : models.value("profiles", json::array())) {
        if (!sameSelection(profile.value("selection", json::object()), model.selection))
            continue;
        model.name = textAt(profile, "name");
        model.available = profile.value("available", true);
        model.unavailableReason = textAt(profile, "unavailable_reason");
    }

    const auto context =
        client_.callTool("get_context", {{"sections", {"policy"}}, {"selection", model.selection}});
    const auto policy = context.value("policy", json::object());
    if (!policy.is_object() || !policy.contains("capabilities"))
        throw UserError("Music Generator nennt keine Grenzen für das aktive Modell. " +
                        textAt(context, "policy_error"));
    model.capabilities = policy["capabilities"];
    return model;
}

std::string MusicGenerator::start(const json& arguments) {
    const auto ids = client_.callTool("generate_music", arguments).value("ids", json::array());
    if (ids.empty() || !ids.front().is_string())
        throw UserError("Music Generator hat keine Song-ID geliefert.");
    return ids.front();
}

SongStatus MusicGenerator::status(const std::string& id) {
    const auto song = client_.callTool("get_song", {{"id", id}, {"wait_seconds", kWaitSeconds}});
    const auto status = textAt(song, "status");
    if (status == "done")
        return finished(song);
    if (status == "error" || status == "cancelled") {
        const auto reason = textAt(song, "message");
        return {SongStatus::Phase::Failed, 0, {},
                reason.empty() ? "Der Song wurde in Music Generator beendet." : reason};
    }
    const auto progress = song.value("progress", json());
    const int percent = progress.is_object() ? progress.value("overall_percent", 0) : 0;
    return {status == "running" ? SongStatus::Phase::Running : SongStatus::Phase::Waiting, percent, {}, {}};
}

void MusicGenerator::cancel(const std::string& id) {
    client_.callTool("cancel_job", {{"target", "song"}, {"id", id}});
}

} // namespace bridge
