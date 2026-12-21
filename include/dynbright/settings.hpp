#pragma once

// The settings shape, the ranges, and the one place a value is clamped. This is a
// header rather than a module because the host test covers it and the test target
// needs no module support.

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <string_view>

#include "dynbright/encoding.hpp"

namespace dynbright::config {

// Bumped when the meaning of a stored key changes, not when one is added.
inline constexpr int CurrentSchema = 1;

struct Settings {
    float brightOverworld = 15.0f;
    float brightNether = 15.0f;
    float brightEnd = 15.0f;
    float brightCustom = 15.0f;
    // Used when the game cannot report a dimension at all, which is not the same as a
    // custom dimension: one is a dimension we do not recognise, the other is no answer.
    float brightUnknown = 15.0f;
    bool adaptive = false;
    float nightStrength = 15.0f;
    int fadeSeconds = 50;
    bool dimOverworld = true;
    bool dimNether = false;
    bool dimEnd = false;
    bool dimCustom = true;
    bool dimUnknown = true;
    // Diagnostics. Both default on: a log nobody can read is worse than a log that is
    // written twice, and the file is the only one a phone user can reach.
    bool logToLogcat = true;
    bool logToFile = true;
};

// Rejects anything that is not wholly a finite number, so a malformed value is
// refused and logged rather than silently becoming zero.
inline bool parseFloat(std::string_view text, float& out) {
    if (text.empty()) return false;
    const std::string buffer(text);
    char* end = nullptr;
    const float value = std::strtof(buffer.c_str(), &end);
    if (end == buffer.c_str() || end == nullptr || *end != '\0') return false;
    if (!std::isfinite(value)) return false;
    out = value;
    return true;
}

inline bool parseFlag(std::string_view text) {
    return text == "true" || text == "1" || text == "on";
}

// Every path into the settings goes through here: the file, the menu, and the
// defaults. A value the module cannot use never reaches the patch.
inline Settings clamp(Settings settings) {
    using dynbright::encoding::MaxStrength;
    using dynbright::encoding::MinNightStrength;
    using dynbright::encoding::MinStrength;

    const auto strength = [](float value) {
        return std::clamp(value, dynbright::encoding::MinStrength,
                          dynbright::encoding::MaxStrength);
    };
    settings.brightOverworld = strength(settings.brightOverworld);
    settings.brightNether = strength(settings.brightNether);
    settings.brightEnd = strength(settings.brightEnd);
    settings.brightCustom = strength(settings.brightCustom);
    settings.brightUnknown = strength(settings.brightUnknown);
    settings.nightStrength =
        std::clamp(settings.nightStrength, MinNightStrength, MaxStrength);
    settings.fadeSeconds = std::clamp(settings.fadeSeconds, 0, 50);
    return settings;
}

// Returns false for a key this build does not know, so a caller can log it rather
// than silently dropping the change.
inline bool applyKey(Settings& settings, std::string_view key, std::string_view value) {
    float number = 0.0f;
    const bool numeric = parseFloat(value, number);
    const auto setNumber = [&](float& field) {
        if (!numeric) return false;
        field = number;
        return true;
    };

    bool accepted = true;
    if (key == "brightOverworld") accepted = setNumber(settings.brightOverworld);
    else if (key == "brightNether") accepted = setNumber(settings.brightNether);
    else if (key == "brightEnd") accepted = setNumber(settings.brightEnd);
    else if (key == "brightCustom") accepted = setNumber(settings.brightCustom);
    else if (key == "brightUnknown") accepted = setNumber(settings.brightUnknown);
    else if (key == "nightStrength") accepted = setNumber(settings.nightStrength);
    else if (key == "fadeSeconds") {
        accepted = numeric;
        if (accepted) settings.fadeSeconds = static_cast<int>(number);
    }
    else if (key == "adaptive") settings.adaptive = parseFlag(value);
    else if (key == "dimOverworld") settings.dimOverworld = parseFlag(value);
    else if (key == "dimNether") settings.dimNether = parseFlag(value);
    else if (key == "dimEnd") settings.dimEnd = parseFlag(value);
    else if (key == "dimCustom") settings.dimCustom = parseFlag(value);
    else if (key == "dimUnknown") settings.dimUnknown = parseFlag(value);
    else return false;

    if (!accepted) return false;
    settings = clamp(settings);
    return true;
}

// The brightness keys only, so "reset" on one page does not touch the others.
inline void resetBrightness(Settings& settings) {
    const Settings defaults;
    settings.brightOverworld = defaults.brightOverworld;
    settings.brightNether = defaults.brightNether;
    settings.brightEnd = defaults.brightEnd;
    settings.brightCustom = defaults.brightCustom;
    settings.brightUnknown = defaults.brightUnknown;
}

// Everything, including the adaptive options and the diagnostics switches.
inline void resetAll(Settings& settings) { settings = Settings{}; }

}  // namespace dynbright::config
