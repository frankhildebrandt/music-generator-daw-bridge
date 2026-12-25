#pragma once

#include <nlohmann/json.hpp>

#include <optional>
#include <string>

namespace bridge {

struct Meter {
    int numerator = 4;
    int denominator = 4;
};

/// What the panel and the DAW ask for. Empty values leave the choice to the app.
struct SongRequest {
    std::string prompt;
    std::string style;
    std::string title;
    bool instrumental = true;
    double seconds = 0;
    std::optional<double> bpm;
    std::optional<Meter> meter;
    std::string key; ///< In the spelling of the app, such as "A minor".
};

/// The active model of the app and what it accepts.
struct Model {
    std::string name;
    nlohmann::json selection;
    nlohmann::json capabilities;
    bool available = true;
    std::string unavailableReason;

    bool accepts(const char* capability) const;
    double minimumSeconds() const;
    double maximumSeconds() const;
};

/// Arguments for `generate_music`, limited to what the model accepts. Throws `UserError` if it cannot work.
nlohmann::json songArguments(const SongRequest& request, const Model& model);

} // namespace bridge
