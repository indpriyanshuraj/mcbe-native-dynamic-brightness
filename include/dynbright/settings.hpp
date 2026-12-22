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
    float brightOverworld = 10.0f;
    float brightNether = 10.0f;
    float brightEnd = 10.0f;
    float brightCustom = 10.0f;
    // Used when the game cannot report a dimension at all, which is not the same as a
    // custom dimension: one is a dimension we do not recognise, the other is no answer.
    float brightUnknown = 10.0f;
    bool adaptive = false;
    float nightStrength = 10.0f;
    int fadeSeconds = 50;
    bool dimOverworld = true;
    bool dimNether = false;
    bool dimEnd = false;
    bool dimCustom = true;
    bool dimUnknown = true;
    // Diagnostics. Both default on: a log nobody can read is worse than a log that is
    // written twice, and the file is the only one a phone user can reach.
    // 0 off, 1 error, 2 warn, 3 info, 4 debug. Filters both sinks.
    int logLevel = 2;
    bool logToLogcat = true;
    // Off by default: a fresh install should not scatter log files until someone asks.
    bool logToFile = false;

    // Debug overrides. "auto" means use what the game reports; anything else replaces it
    // before brightness is chosen, so a dimension or a time of day can be tested without
    // walking through a portal or waiting for sunset.
    std::string forceDimension = "auto";
    std::string forceClock = "auto";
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
    settings.logLevel = std::clamp(settings.logLevel, 0, 4);

    // A typo in the file must not leave the mod forcing a dimension that does not exist.
    static constexpr std::string_view kDimensions[] = {"auto", "overworld", "nether", "end",
                                                       "custom", "unknown"};
    static constexpr std::string_view kClocks[] = {"auto", "day", "night", "unavailable"};
    const auto known = [](const std::string& value, const auto& allowed) {
        for (const auto& option : allowed) {
            if (value == option) return true;
        }
        return false;
    };
    if (!known(settings.forceDimension, kDimensions)) settings.forceDimension = "auto";
    if (!known(settings.forceClock, kClocks)) settings.forceClock = "auto";
    return settings;
}

// One table, three readers. The menu writes through applyKey, the menu reads through
// numberFor and flagFor, and the config file has its own key list. Keeping the mapping in
// one place is the difference between "a new setting is wired everywhere" and "a new
// setting is wired into two of the four paths and nobody notices" - which is exactly what
// happened to the logging switches.
struct KeyBinding {
    enum class Kind { Number, Flag, Integer, Text } kind;
    std::string_view key;
    float Settings::* number;
    bool Settings::* flag;
    int Settings::* integer;
    std::string Settings::* text;
};

inline constexpr KeyBinding KeyBindings[] = {
    {KeyBinding::Kind::Number, "brightOverworld", &Settings::brightOverworld, nullptr, nullptr, nullptr},
    {KeyBinding::Kind::Number, "brightNether", &Settings::brightNether, nullptr, nullptr, nullptr},
    {KeyBinding::Kind::Number, "brightEnd", &Settings::brightEnd, nullptr, nullptr, nullptr},
    {KeyBinding::Kind::Number, "brightCustom", &Settings::brightCustom, nullptr, nullptr, nullptr},
    {KeyBinding::Kind::Number, "brightUnknown", &Settings::brightUnknown, nullptr, nullptr, nullptr},
    {KeyBinding::Kind::Number, "nightStrength", &Settings::nightStrength, nullptr, nullptr, nullptr},
    {KeyBinding::Kind::Integer, "fadeSeconds", nullptr, nullptr, &Settings::fadeSeconds, nullptr},
    {KeyBinding::Kind::Flag, "adaptive", nullptr, &Settings::adaptive, nullptr, nullptr},
    {KeyBinding::Kind::Flag, "dimOverworld", nullptr, &Settings::dimOverworld, nullptr, nullptr},
    {KeyBinding::Kind::Flag, "dimNether", nullptr, &Settings::dimNether, nullptr, nullptr},
    {KeyBinding::Kind::Flag, "dimEnd", nullptr, &Settings::dimEnd, nullptr, nullptr},
    {KeyBinding::Kind::Flag, "dimCustom", nullptr, &Settings::dimCustom, nullptr, nullptr},
    {KeyBinding::Kind::Flag, "dimUnknown", nullptr, &Settings::dimUnknown, nullptr, nullptr},
    {KeyBinding::Kind::Flag, "logToLogcat", nullptr, &Settings::logToLogcat, nullptr, nullptr},
    {KeyBinding::Kind::Flag, "logToFile", nullptr, &Settings::logToFile, nullptr, nullptr},
    {KeyBinding::Kind::Integer, "logLevel", nullptr, nullptr, &Settings::logLevel, nullptr},
    {KeyBinding::Kind::Text, "forceDimension", nullptr, nullptr, nullptr, &Settings::forceDimension},
    {KeyBinding::Kind::Text, "forceClock", nullptr, nullptr, nullptr, &Settings::forceClock},
};

[[nodiscard]] inline const KeyBinding* findBinding(std::string_view key) {
    for (const auto& binding : KeyBindings) {
        if (binding.key == key) return &binding;
    }
    return nullptr;
}

// What the menu shows for a numeric key, or 0 for a key that is not one.
[[nodiscard]] inline float numberFor(const Settings& settings, std::string_view key) {
    const KeyBinding* binding = findBinding(key);
    if (binding == nullptr) return 0.0f;
    if (binding->kind == KeyBinding::Kind::Number) return settings.*(binding->number);
    if (binding->kind == KeyBinding::Kind::Integer) {
        return static_cast<float>(settings.*(binding->integer));
    }
    return 0.0f;
}

// What the menu shows for a text key, or empty for a key that is not one.
[[nodiscard]] inline std::string textFor(const Settings& settings, std::string_view key) {
    const KeyBinding* binding = findBinding(key);
    if (binding == nullptr || binding->kind != KeyBinding::Kind::Text) return {};
    return settings.*(binding->text);
}

// What the menu shows for a switch, or false for a key that is not one.
[[nodiscard]] inline bool flagFor(const Settings& settings, std::string_view key) {
    const KeyBinding* binding = findBinding(key);
    if (binding == nullptr || binding->kind != KeyBinding::Kind::Flag) return false;
    return settings.*(binding->flag);
}

// Returns false for a key this build does not know, so a caller can log it rather
// than silently dropping the change.
inline bool applyKey(Settings& settings, std::string_view key, std::string_view value) {
    const KeyBinding* binding = findBinding(key);
    if (binding == nullptr) return false;

    switch (binding->kind) {
        case KeyBinding::Kind::Number: {
            float number = 0.0f;
            if (!parseFloat(value, number)) return false;
            settings.*(binding->number) = number;
            break;
        }
        case KeyBinding::Kind::Integer: {
            float number = 0.0f;
            if (!parseFloat(value, number)) return false;
            settings.*(binding->integer) = static_cast<int>(number);
            break;
        }
        case KeyBinding::Kind::Flag:
            settings.*(binding->flag) = parseFlag(value);
            break;
        case KeyBinding::Kind::Text:
            settings.*(binding->text) = std::string(value);
            break;
    }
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

// Adaptive only: the toggle, the night value, the fade and the dimension chips.
inline void resetAdaptive(Settings& settings) {
    const Settings defaults;
    settings.adaptive = defaults.adaptive;
    settings.nightStrength = defaults.nightStrength;
    settings.fadeSeconds = defaults.fadeSeconds;
    settings.dimOverworld = defaults.dimOverworld;
    settings.dimNether = defaults.dimNether;
    settings.dimEnd = defaults.dimEnd;
    settings.dimCustom = defaults.dimCustom;
    settings.dimUnknown = defaults.dimUnknown;
}

// Developer options only: verbosity, both sinks and the debug overrides.
inline void resetDeveloper(Settings& settings) {
    const Settings defaults;
    settings.logLevel = defaults.logLevel;
    settings.logToLogcat = defaults.logToLogcat;
    settings.logToFile = defaults.logToFile;
    settings.forceDimension = defaults.forceDimension;
    settings.forceClock = defaults.forceClock;
}

// Everything, including the adaptive options and the diagnostics switches.
inline void resetAll(Settings& settings) { settings = Settings{}; }

}  // namespace dynbright::config
