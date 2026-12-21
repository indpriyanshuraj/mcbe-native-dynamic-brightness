// Preloader lifecycle adapter. Nothing here knows whether a menu exists: the ui
// layer is compiled in only for the .mcmod target and attaches through bridge.hpp.

#include <pl/Logger.hpp>
#include <pl/Mod.hpp>

#include <atomic>
#include <cstdio>
#include <filesystem>
#include <string>
#include <string_view>

#include "bridge.hpp"
#include "dynbright/settings.hpp"
#include "tick.hpp"
#include "version_gen.hpp"

#if defined(DYNB_WITH_UI)
namespace dynbright::ui {
void attach(pl::mod::ModContext& context);
}
#endif

import dynbright.brightness;
import dynbright.config;
import dynbright.signatures;

namespace {

dynbright::brightness::Controller g_controller;
dynbright::config::Settings g_settings;
std::atomic<bool> g_active{false};
pl::log::Logger* g_logger = nullptr;
std::filesystem::path g_configPath;
std::string g_diagnostics = "not loaded yet";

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
    g_logger->warn("{}", line);
}

void logReport() {
    g_diagnostics.clear();
    for (const auto& entry : dynbright::signatures::report()) {
        if (g_logger != nullptr) {
            g_logger->info("signature {} -> {:#x} ({})", entry.id, entry.address,
                           entry.resolved ? "ok" : "missing");
        }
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
void onTick(int dimensionId, int dayTicks, bool clockAvailable) {
    g_controller.update(dayTicks, dimensionId, clockAvailable);
}

}  // namespace

namespace dynbright::host {

const char* diagnosticsText() { return g_diagnostics.c_str(); }

float settingsNumber(const char* key) {
    if (key == nullptr) return 0.0f;
    const std::string_view name{key};
    if (name == "brightOverworld") return g_settings.brightOverworld;
    if (name == "brightNether") return g_settings.brightNether;
    if (name == "brightEnd") return g_settings.brightEnd;
    if (name == "brightCustom") return g_settings.brightCustom;
    if (name == "brightUnknown") return g_settings.brightUnknown;
    if (name == "nightStrength") return g_settings.nightStrength;
    if (name == "fadeSeconds") return static_cast<float>(g_settings.fadeSeconds);
    return 0.0f;
}

bool settingsFlag(const char* key) {
    if (key == nullptr) return false;
    const std::string_view name{key};
    if (name == "adaptive") return g_settings.adaptive;
    if (name == "dimOverworld") return g_settings.dimOverworld;
    if (name == "dimNether") return g_settings.dimNether;
    if (name == "dimEnd") return g_settings.dimEnd;
    if (name == "dimCustom") return g_settings.dimCustom;
    if (name == "dimUnknown") return g_settings.dimUnknown;
    return false;
}

bool isEnabled() { return g_active.load(std::memory_order_relaxed); }

void setEnabled(bool enabled) {
    g_active.store(enabled, std::memory_order_relaxed);
    g_controller.setActive(enabled);
    if (!enabled) g_controller.restoreNow();
}

void setConfigValue(const char* key, const char* value) {
    if (key == nullptr || value == nullptr) return;
    // applyKey clamps, so the menu cannot push a value the file loader would reject.
    if (!dynbright::config::applyKey(g_settings, key, value)) {
        if (g_logger != nullptr) g_logger->warn("unknown setting '{}'", key);
        return;
    }
    applySettings();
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
        // Error level on purpose: a viewer that hides info hides everything this mod
        // says, and then "no logs" is indistinguishable from "not loaded". One error line
        // makes the difference obvious.
        g_logger->error("Dynamic Brightness {} starting (Minecraft {})",
                        dynbright::version::Version,
                        dynbright::version::MinecraftSupported);

        logReport();
        logSummary();
        g_logger->info("build {} · {} via {} · {}/{} signatures", 
                       dynbright::signatures::activeVersion().empty()
                           ? std::string_view("unrecognised")
                           : dynbright::signatures::activeVersion(),
                       dynbright::signatures::confidenceName(),
                       dynbright::signatures::sourceName(),
                       dynbright::signatures::resolvedCount(),
                       dynbright::signatures::report().size());
#if defined(DYNB_WITH_UI)
        // Registered before anything can fail: a module that is missing from the menu
        // cannot explain itself, and the diagnostics row is the only place a user sees
        // which signature did not resolve.
        dynbright::ui::attach(context);
#endif

        if (dynbright::signatures::lightGetter() == 0) {
            g_logger->error("light getter signature not resolved, module stays inactive");
            return true;
        }
        if (!g_controller.attach()) {
            g_logger->error("the light getter does not look like the expected stub, "
                            "refusing to patch");
            return true;
        }
        if (dynbright::signatures::anyAmbiguous()) {
            g_logger->warn("at least one signature matched more than once; the first match "
                           "was used, so a wrong build is possible");
        }
        g_controller.configure(g_settings);
        dynbright::host::startTicking(*g_logger, &onTick);
        g_logger->info("Dynamic Brightness {} for Minecraft {} loaded: Overworld {:.1f}, adaptive {}",
                       dynbright::version::Version, dynbright::version::MinecraftSupported,
                       g_settings.brightOverworld, g_settings.adaptive ? "on" : "off");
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
