module;

#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <string>

#include "dynbright/settings.hpp"

export module dynbright.config;

export namespace dynbright::config {

// Missing keys keep their default, wrong types are ignored, non-finite numbers are
// rejected, and the result is clamped: a hand-edited file cannot reach the patch.
Settings load(const std::filesystem::path& file);

// Writes the file and returns false if it could not be created.
bool save(const std::filesystem::path& file, const Settings& settings);

std::string toJson(const Settings& settings);

// Creates the file with defaults when it is missing, so there is something to edit.
bool ensureExists(const std::filesystem::path& file);

}  // namespace dynbright::config

namespace {

float readNumber(const nlohmann::json& json, const char* key, float fallback) {
    const auto it = json.find(key);
    if (it == json.end() || !it->is_number()) return fallback;
    const float value = it->get<float>();
    return std::isfinite(value) ? value : fallback;
}

bool readFlag(const nlohmann::json& json, const char* key, bool fallback) {
    const auto it = json.find(key);
    if (it == json.end() || !it->is_boolean()) return fallback;
    return it->get<bool>();
}

int readInt(const nlohmann::json& json, const char* key, int fallback) {
    const auto it = json.find(key);
    if (it == json.end() || !it->is_number_integer()) return fallback;
    return it->get<int>();
}

std::string readText(const nlohmann::json& json, const char* key, const std::string& fallback) {
    const auto it = json.find(key);
    if (it == json.end() || !it->is_string()) return fallback;
    return it->get<std::string>();
}

}  // namespace

namespace dynbright::config {

Settings load(const std::filesystem::path& file) {
    Settings settings;
    std::ifstream in(file);
    if (!in) return settings;
    nlohmann::json json;
    try {
        in >> json;
    } catch (...) {
        return settings;
    }
    if (!json.is_object()) return settings;

    settings.brightOverworld = readNumber(json, "brightOverworld", settings.brightOverworld);
    settings.brightNether = readNumber(json, "brightNether", settings.brightNether);
    settings.brightEnd = readNumber(json, "brightEnd", settings.brightEnd);
    settings.brightCustom = readNumber(json, "brightCustom", settings.brightCustom);
    settings.brightUnknown = readNumber(json, "brightUnknown", settings.brightUnknown);
    settings.adaptive = readFlag(json, "adaptive", settings.adaptive);
    settings.nightStrength = readNumber(json, "nightStrength", settings.nightStrength);
    settings.fadeSeconds =
        static_cast<int>(readNumber(json, "fadeSeconds", static_cast<float>(settings.fadeSeconds)));
    settings.dimOverworld = readFlag(json, "dimOverworld", settings.dimOverworld);
    settings.dimNether = readFlag(json, "dimNether", settings.dimNether);
    settings.dimEnd = readFlag(json, "dimEnd", settings.dimEnd);
    settings.dimCustom = readFlag(json, "dimCustom", settings.dimCustom);
    settings.dimUnknown = readFlag(json, "dimUnknown", settings.dimUnknown);
    settings.logToLogcat = readFlag(json, "logToLogcat", settings.logToLogcat);
    settings.logToFile = readFlag(json, "logToFile", settings.logToFile);
    settings.logLevel = readInt(json, "logLevel", settings.logLevel);
    settings.forceDimension = readText(json, "forceDimension", settings.forceDimension);
    settings.forceClock = readText(json, "forceClock", settings.forceClock);
    return clamp(settings);
}

std::string toJson(const Settings& settings) {
    const nlohmann::json json{
        {"schema", CurrentSchema},
        {"brightOverworld", settings.brightOverworld},
        {"brightNether", settings.brightNether},
        {"brightEnd", settings.brightEnd},
        {"brightCustom", settings.brightCustom},
        {"brightUnknown", settings.brightUnknown},
        {"adaptive", settings.adaptive},
        {"nightStrength", settings.nightStrength},
        {"fadeSeconds", settings.fadeSeconds},
        {"dimOverworld", settings.dimOverworld},
        {"dimNether", settings.dimNether},
        {"dimEnd", settings.dimEnd},
        {"dimCustom", settings.dimCustom},
        {"dimUnknown", settings.dimUnknown},
        {"logToLogcat", settings.logToLogcat},
        {"logToFile", settings.logToFile},
        {"logLevel", settings.logLevel},
        {"forceDimension", settings.forceDimension},
        {"forceClock", settings.forceClock},
    };
    // Minified: the file is machine state, and a pretty copy is three times the bytes
    // for a human who will read the menu instead.
    return json.dump();
}

bool save(const std::filesystem::path& file, const Settings& settings) {
    std::ofstream out(file);
    if (!out) return false;
    out << toJson(clamp(settings)) << '\n';
    return out.good();
}

bool ensureExists(const std::filesystem::path& file) {
    std::error_code error;
    if (std::filesystem::exists(file, error)) return false;
    return save(file, Settings{});
}

}  // namespace dynbright::config
