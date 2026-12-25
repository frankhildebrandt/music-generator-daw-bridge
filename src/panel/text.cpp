#include "panel/text.h"

#include <cmath>
#include <cstdio>

namespace bridge {

std::string number(double value) {
    const auto tenths = std::llround(value * 10);
    auto text = std::to_string(tenths / 10);
    if (tenths % 10 != 0)
        text += "," + std::to_string(std::abs(tenths % 10));
    return text;
}

std::string clock(double seconds) {
    const auto tenths = std::llround(std::abs(seconds) * 10);
    char text[48];
    std::snprintf(text, sizeof text, "%s%lld:%02lld,%lld", seconds < 0 ? "-" : "", tenths / 600, tenths / 10 % 60,
                  tenths % 10);
    return text;
}

std::string yesNo(bool value) {
    return value ? "ja" : "nein";
}

} // namespace bridge
