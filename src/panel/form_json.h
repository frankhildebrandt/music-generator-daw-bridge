#pragma once

#include "panel/workspace.h"

#include <nlohmann/json.hpp>

namespace bridge {

inline void to_json(nlohmann::json& json, const Form& form) {
    json = {{"prompt", form.prompt}, {"style", form.style}, {"instrumental", form.instrumental},
            {"seconds", form.seconds}};
}

inline void from_json(const nlohmann::json& json, Form& form) {
    form.prompt = json.value("prompt", "");
    form.style = json.value("style", "");
    form.instrumental = json.value("instrumental", true);
    form.seconds = json.value("seconds", "");
}

} // namespace bridge
