// Preloader lifecycle adapter. Nothing here knows whether a menu exists: the ui
// layer is compiled in only for the .mcmod target and attaches through bridge.hpp.

#include <pl/Logger.hpp>
#include <pl/Mod.hpp>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <system_error>
#include <filesystem>
#include <string>
#include <string_view>

#include "bridge.hpp"
#include "dynbright/logging.hpp"
#include "dynbright/settings.hpp"
#include "version_gen.hpp"

#if defined(DYNB_WITH_UI)
namespace dynbright::ui {
void attach(pl::mod::ModContext& context);
}
#endif

import dynbright.brightness;
import dynbright.config;
import dynbright.signatures;
import dynbright.tick;

namespace {

dynbright::brightness::Controller g_controller;
dynbright::config::Settings g_settings;
std::atomic<bool> g_active{false};
pl::log::Logger* g_logger = nullptr;
std::filesystem::path g_configPath;
std::string g_diagnostics = "not loaded yet";
void (*g_enabledHook)(bool) = nullptr;
void (*g_settingsHook)() = nullptr;
int g_lastDimension = -1;
int g_lastDayTicks = -1;
bool g_lastClock = false;
bool g_schemaDirty = false;
std::chrono::steady_clock::time_point g_schemaDirtyAt{};
std::string g_lastResetKey;
std::chrono::steady_clock::time_point g_lastResetAt{};

// The tick is the only timer this mod has, so it also flushes the deferred schema push.
void pushSchemaIfDue(bool force) {
    if (!g_schemaDirty || g_settingsHook == nullptr) return;
    const auto now = std::chrono::steady_clock::now();
    if (!force && now - g_schemaDirtyAt < std::chrono::milliseconds(250)) return;
    g_schemaDirty = false;
    g_settingsHook();
}


// logcat is unreachable from a launcher: its log viewer runs `logcat --pid <launcher pid>`,
// and the mod lives in the game's process. So every line also goes to a file next to the
// config, which a user can open without a computer.
// Verbosity gate. 0 off, 1 error, 2 warn, 3 info, 4 debug.
bool logAllowed(int level) {
    return dynbright::logging::allowed(g_settings.logLevel, level);
}

// logs/ beside the config, one file that rotates at two megabytes. Rotating rather than
// truncating keeps the run before the failure, which is usually the one that matters.
void rotateLogs(const std::filesystem::path& folder) {
    std::error_code ignored;
    const auto current = folder / "DynamicBrightness.log";
    const auto stamp = std::chrono::system_clock::now();
    const auto ticks = std::chrono::duration_cast<std::chrono::seconds>(
                           stamp.time_since_epoch()).count();
    std::filesystem::rename(current, folder / ("DynamicBrightness-" + std::to_string(ticks) + ".log"),
                            ignored);

    // Keep the newest few, so a long session cannot fill the folder.
    std::vector<std::filesystem::directory_entry> rotated;
    for (const auto& entry : std::filesystem::directory_iterator(folder, ignored)) {
        const auto name = entry.path().filename().string();
        if (name.rfind("DynamicBrightness-", 0) == 0 && entry.path().extension() == ".log") {
            rotated.push_back(entry);
        }
    }
    std::sort(rotated.begin(), rotated.end(), [](const auto& left, const auto& right) {
        return left.path().filename().string() > right.path().filename().string();
    });
    for (std::size_t index = static_cast<std::size_t>(dynbright::logging::KeepFiles);
         index < rotated.size(); ++index) {
        std::filesystem::remove(rotated[index].path(), ignored);
    }
}

void logToFile(const char* level, const std::string& text) {
    if (!g_settings.logToFile) return;
    if (g_configPath.empty()) return;

    std::error_code ignored;
    const auto folder = g_configPath.parent_path() / "logs";
    std::filesystem::create_directories(folder, ignored);
    const auto path = folder / "DynamicBrightness.log";

    const std::string line = std::string("[") + level + "] " + text + "\n";
    const auto size = std::filesystem::file_size(path, ignored);
    if (!ignored && dynbright::logging::shouldRotate(size, line.size())) {
        rotateLogs(folder);
    }

    std::ofstream out(path, std::ios::app);
    if (!out) return;
    out << line;
}

void logInfo(const std::string& text) {
    if (!logAllowed(3)) return;
    if (g_logger && g_settings.logToLogcat) g_logger->info("{}", text);
    logToFile("I", text);
}

void logWarn(const std::string& text) {
    if (!logAllowed(2)) return;
    if (g_logger && g_settings.logToLogcat) g_logger->warn("{}", text);
    logToFile("W", text);
}

void logError(const std::string& text) {
    if (!logAllowed(1)) return;
    if (g_logger && g_settings.logToLogcat) g_logger->error("{}", text);
    logToFile("E", text);
}

// One line with everything a bug report needs, so a user copies one line instead of five.
// The preloader logger writes through __android_log_print, so this lands in logcat under
// the mod's name, which is what the launcher's log viewer shows.
void logSummary() {
    if (g_logger == nullptr) return;
    std::string line = "[dynbright] build=";
    line += dynbright::signatures::activeVersion().empty()
                ? "unknown"
                : std::string(dynbright::signatures::activeVersion());
    line += " confidence=";
    line += dynbright::signatures::confidenceName();
    line += " source=";
    line += dynbright::signatures::sourceName();
    for (const auto& rejected : dynbright::signatures::rejectedSets()) {
        line += " tried=";
        line += rejected.version;
        line += "(";
        line += std::to_string(rejected.resolved);
        line += "/";
        line += std::to_string(rejected.required);
        line += ")";
    }
    line += " signatures=";
    line += std::to_string(dynbright::signatures::resolvedCount());
    line += "/";
    line += std::to_string(dynbright::signatures::report().size());
    line += " light=0x";
    char address[32];
    std::snprintf(address, sizeof(address), "%lx",
                  static_cast<unsigned long>(dynbright::signatures::lightGetter()));
    line += address;
    line += " tick=0x";
    std::snprintf(address, sizeof(address), "%lx",
                  static_cast<unsigned long>(dynbright::signatures::normalTick()));
    line += address;
    // Warn, not info: a launcher log viewer that hides info would hide exactly the line
    // needed to diagnose the mod. It is one line, and it is the one worth seeing.
    if (g_logger && g_settings.logToLogcat) g_logger->info("{}", line);
    logToFile("I", line);
}

void logReport() {
    g_diagnostics.clear();
    for (const auto& entry : dynbright::signatures::report()) {
        logInfo(fmt::format("signature {} -> {:#x} ({})", entry.id, entry.address,
                            entry.resolved ? "ok" : "missing"));
        if (!g_diagnostics.empty()) g_diagnostics += "  \u00b7  ";
        g_diagnostics += entry.id;
        if (!entry.resolved) g_diagnostics += " missing";
        else if (entry.ambiguous) g_diagnostics += " ambiguous";
        else g_diagnostics += " ok";
    }
    if (g_diagnostics.empty()) g_diagnostics = "no signatures compiled in";
    g_diagnostics += "  \u00b7  build ";
    g_diagnostics += dynbright::signatures::activeVersion().empty()
                         ? std::string("unrecognised")
                         : std::string(dynbright::signatures::activeVersion());
    g_diagnostics += " (";
    g_diagnostics += dynbright::signatures::confidenceName();
    g_diagnostics += ")";
}

void applySettings() {
    g_controller.configure(g_settings);
    dynbright::config::save(g_configPath, g_settings);
}

// Called from the tick thread, 20 times a second.
// Applies the debug overrides before anything reads the values, so a forced dimension or
// clock travels through exactly the same code as the real one.
void applyForces(int& dimensionId, int& dayTicks, bool& clockAvailable) {
    const auto& dimension = g_settings.forceDimension;
    if (dimension == "overworld") dimensionId = 0;
    else if (dimension == "nether") dimensionId = 1;
    else if (dimension == "end") dimensionId = 2;
    else if (dimension == "custom") dimensionId = 3;
    else if (dimension == "unknown") dimensionId = -1;

    const auto& clock = g_settings.forceClock;
    if (clock == "day") {
        dayTicks = 6000;
        clockAvailable = true;
    } else if (clock == "night") {
        dayTicks = 18000;
        clockAvailable = true;
    } else if (clock == "unavailable") {
        dayTicks = -1;
        clockAvailable = false;
    }
}

void onTick(int dimensionId, int dayTicks, bool clockAvailable) {
    pushSchemaIfDue(false);
    applyForces(dimensionId, dayTicks, clockAvailable);
    g_lastDimension = dimensionId;
    g_lastDayTicks = dayTicks;
    g_lastClock = clockAvailable;
    g_controller.update(dayTicks, dimensionId, clockAvailable);
}

}  // namespace

namespace dynbright::host {

const char* diagnosticsText() { return g_diagnostics.c_str(); }

void logMenuOutcome(const char* text) { logInfo(std::string("menu: ") + (text ? text : "")); }

const char* aboutText() {
    static std::string text = [] {
        std::string value = "Dynamic Brightness ";
        value += dynbright::version::Version;
        value += ", a native Android mod for Minecraft Bedrock.\n";
        value += "Website: indpriyanshuraj.github.io/mcbe-native-dynamic-brightness\n";
        value += "Catalogue: levimc.org/mods/github.com/indpriyanshuraj/mcbe-native-dynamic-brightness\n";
        value += "Source and issues: github.com/indpriyanshuraj/mcbe-native-dynamic-brightness\n";
        value += "Questions and ideas: the Discussions tab of the repository.";
        return value;
    }();
    return text.c_str();
}

void onKeybind(bool isDown) {
    // Only on press: a keybind module reports both edges, and toggling on both would
    // cancel itself out.
    if (!isDown) return;
    setEnabled(!isEnabled());
}

float settingsNumber(const char* key) {
    if (key == nullptr) return 0.0f;
    return dynbright::config::numberFor(g_settings, key);
}

std::string settingsText(const char* key) {
    if (key == nullptr) return {};
    return dynbright::config::textFor(g_settings, key);
}

bool settingsFlag(const char* key) {
    if (key == nullptr) return false;
    return dynbright::config::flagFor(g_settings, key);
}

bool isEnabled() { return g_active.load(std::memory_order_relaxed); }

void setEnabled(bool enabled) {
    const bool changed = g_active.exchange(enabled, std::memory_order_relaxed) != enabled;
    // One call, one lock: the tick cannot slip in between stopping and restoring.
    g_controller.setActiveAndRestore(enabled);
    logInfo(fmt::format("brightness {}", enabled ? "on" : "off"));
    if (changed && g_enabledHook != nullptr) g_enabledHook(enabled);
}

void setEnabledChangedHook(void (*hook)(bool)) { g_enabledHook = hook; }
void setSettingsChangedHook(void (*hook)()) { g_settingsHook = hook; }

int lastDimension() { return g_lastDimension; }
int lastDayTicks() { return g_lastDayTicks; }
bool lastClockAvailable() { return g_lastClock; }

void setConfigValue(const char* key, const char* value) {
    if (key != nullptr) {
        const std::string_view name{key};

        // The keybind control sends its assignment here. It is the launcher's to keep, and
        // treating it as an unknown setting was noise in the log.
        if (name == "keybind") {
            logInfo(fmt::format("keybind set to '{}'", value ? value : ""));
            return;
        }

        if (name == "deleteLogs") {
            std::size_t removed = 0;
            std::error_code ignored;
            // Both places a log can be: the folder this build writes, and the file an
            // older build left beside the config.
            for (const auto& folder : {g_configPath.parent_path() / "logs",
                                       g_configPath.parent_path()}) {
                for (const auto& entry :
                     std::filesystem::directory_iterator(folder, ignored)) {
                    const auto filename = entry.path().filename().string();
                    if (filename.rfind("DynamicBrightness", 0) == 0 &&
                        entry.path().extension() == ".log") {
                        std::filesystem::remove(entry.path(), ignored);
                        if (!ignored) ++removed;
                    }
                }
            }
            // Written after the delete, so the file records that the delete happened.
            logWarn(fmt::format("deleted {} log file(s)", removed));
            return;
        }

        if (name == "resetBrightness" || name == "resetAdaptive" ||
            name == "resetDeveloper" || name == "resetAll") {
            // Both the legacy entry and the schema node dispatch the click, so one tap
            // arrives twice. Ignore the repeat rather than resetting and re-saving.
            const auto now = std::chrono::steady_clock::now();
            if (g_lastResetKey == name && now - g_lastResetAt < std::chrono::milliseconds(400)) {
                return;
            }
            g_lastResetKey = std::string(name);
            g_lastResetAt = now;

            if (name == "resetAll") dynbright::config::resetAll(g_settings);
            else if (name == "resetAdaptive") dynbright::config::resetAdaptive(g_settings);
            else if (name == "resetDeveloper") dynbright::config::resetDeveloper(g_settings);
            else dynbright::config::resetBrightness(g_settings);

            dynbright::config::save(g_configPath, g_settings);
            g_controller.configure(g_settings);
            // Re-apply with the dimension the tick last saw. Using -1 here put the Unknown
            // value on the world the player was standing in.
            g_controller.update(g_lastDayTicks, g_lastDimension, g_lastClock);
            logWarn(fmt::format("settings reset: {} (dimension {})", name, g_lastDimension));
            g_schemaDirty = true;
            pushSchemaIfDue(true);
            return;
        }
    }
    if (key == nullptr || value == nullptr) return;
    // applyKey clamps, so the menu cannot push a value the file loader would reject.
    if (!dynbright::config::applyKey(g_settings, key, value)) {
        logWarn(fmt::format("unknown setting '{}'", key));
        return;
    }
    applySettings();
    logInfo(fmt::format("setting {} = {}", key, value));
    // The menu's copy of the values lives in the schema we sent it, so it has to be sent
    // again or reopening the menu shows what was there at load. Throttled because a
    // slider drag produces one of these per step; the tick finishes the job.
    g_schemaDirty = true;
    g_schemaDirtyAt = std::chrono::steady_clock::now();
    pushSchemaIfDue(true);
}

}  // namespace dynbright::host

namespace {

class DynamicBrightness {
public:
    bool load(pl::mod::ModContext& context) {
        g_logger = &context.logger();
        g_configPath = context.modRootPath() / "config.json";
        // Create the file on first run, so there is something to edit by hand.
        dynbright::config::ensureExists(g_configPath);
        g_settings = dynbright::config::load(g_configPath);
        // Info, not error: this is a normal start. It used to be an error because nothing
        // was visible anywhere, which made every healthy run look like a failure.
        logInfo(fmt::format("Dynamic Brightness {} starting", dynbright::version::Version));

        logReport();
        logSummary();
        {
            const auto cost = dynbright::signatures::scanCost();
            logInfo(fmt::format("scanned {:.1f} MB across {} segment(s) for {} pattern(s)",
                                static_cast<double>(cost.bytes) / (1024.0 * 1024.0),
                                cost.segments, cost.patterns));
        }
        logInfo(fmt::format("build {} · {} via {} · {}/{} signatures", 
                       dynbright::signatures::activeVersion().empty()
                           ? std::string_view("unrecognised")
                           : dynbright::signatures::activeVersion(),
                       dynbright::signatures::confidenceName(),
                       dynbright::signatures::sourceName(),
                       dynbright::signatures::resolvedCount(),
                       dynbright::signatures::report().size()));
#if defined(DYNB_WITH_UI)
        // Registered before anything can fail: a module that is missing from the menu
        // cannot explain itself, and the diagnostics row is the only place a user sees
        // which signature did not resolve.
        dynbright::ui::attach(context);
#endif

        if (dynbright::signatures::lightGetter() == 0) {
            logError("light getter signature not resolved, module stays inactive");
            return true;
        }
        if (!g_controller.attach()) {
            logError("the light getter does not look like the expected stub, refusing to patch");
            return true;
        }
        if (dynbright::signatures::anyAmbiguous()) {
            // A pattern matching twice means two candidate addresses, not a wrong build.
            logWarn("at least one signature matched more than once; the first match was used");
        }
        // A set covers a range of builds, and a newer set may have been tried first and
        // failed. Both are facts about the game, not errors, but they explain the choice.
        for (const auto& rejected : dynbright::signatures::rejectedSets()) {
            logWarn(fmt::format("set {} did not resolve ({}/{}) before using {}",
                                rejected.version, rejected.resolved, rejected.required,
                                dynbright::signatures::activeVersion()));
        }
        g_controller.configure(g_settings);
        dynbright::host::startTicking(*g_logger, &onTick);
        logInfo(fmt::format("Dynamic Brightness {} for Minecraft {} loaded: Overworld {:.1f}, adaptive {}",
                       dynbright::version::Version, dynbright::version::MinecraftSupported,
                       g_settings.brightOverworld, g_settings.adaptive ? "on" : "off"));
        return true;
    }

    bool enable(pl::mod::ModContext&) {
        dynbright::host::setEnabled(true);
        return true;
    }

    bool disable(pl::mod::ModContext&) {
        dynbright::host::setEnabled(false);
        return true;
    }

    bool unload(pl::mod::ModContext&) {
        g_controller.setActive(false);
        g_controller.restoreNow();
        dynbright::host::stopTicking();
        return true;
    }
};

DynamicBrightness g_instance;

}  // namespace

PL_REGISTER_MOD(DynamicBrightness, g_instance);
