// Host test for the settings shape: ranges, clamping and the menu key path.

#include <cstdio>

#include "dynbright/settings.hpp"

namespace {

int failures = 0;

void check(bool condition, const char* what) {
    if (!condition) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}

}  // namespace

int runSettingsChecks() {
    using namespace dynbright::config;

    Settings defaults;
    check(defaults.brightOverworld == 15.0f, "default brightness is full");
    check(defaults.adaptive == false, "adaptive is off by default");
    check(defaults.fadeSeconds == 50, "default fade is 50 s");

    // Clamping is the only gate, so it has to hold at both ends and for garbage.
    Settings wild;
    wild.brightOverworld = -5.0f;
    wild.brightNether = 99.0f;
    wild.nightStrength = 0.0f;
    wild.fadeSeconds = -20;
    const auto bounded = clamp(wild);
    check(bounded.brightOverworld == 0.0f, "brightness clamps up to 0, which is black");
    check(bounded.brightNether == 15.0f, "brightness clamps down to the ceiling");
    check(bounded.nightStrength == 0.0f, "night clamps to 0 like brightness");
    check(bounded.fadeSeconds == 0, "fade clamps to zero");

    // The menu path.
    Settings fromMenu;
    check(applyKey(fromMenu, "brightOverworld", "4"), "menu accepts a known key");
    check(fromMenu.brightOverworld == 4.0f, "menu value applied");
    check(applyKey(fromMenu, "brightNether", "40"), "menu accepts out-of-range");
    check(fromMenu.brightNether == 15.0f, "menu value clamped on apply");
    check(applyKey(fromMenu, "adaptive", "true"), "menu toggles a flag");
    check(fromMenu.adaptive, "flag set");
    check(applyKey(fromMenu, "adaptive", "false"), "menu clears a flag");
    check(!fromMenu.adaptive, "flag cleared");
    check(!applyKey(fromMenu, "m_strength", "8"), "unknown key is refused");
    check(!applyKey(fromMenu, "fadeSeconds", "abc"), "non-numeric value is refused");
    check(fromMenu.fadeSeconds == 50, "a refused value leaves the setting alone");
    check(!applyKey(fromMenu, "brightEnd", ""), "empty value is refused");
    check(!applyKey(fromMenu, "brightEnd", "12abc"), "trailing garbage is refused");
    check(applyKey(fromMenu, "brightEnd", "7.5"), "a clean number is accepted");
    check(fromMenu.brightEnd == 7.5f, "clean number applied");

    // Unknown is its own key, not an alias for Custom.
    Settings split;
    check(applyKey(split, "brightUnknown", "5"), "unknown brightness is a key");
    check(split.brightUnknown == 5.0f, "unknown brightness applied");
    check(split.brightCustom == 15.0f, "setting unknown leaves custom alone");
    check(applyKey(split, "dimUnknown", "false"), "unknown chip is a key");
    check(!split.dimUnknown, "unknown chip cleared");

    // Every dimension key exists, so a missing one is caught here and not on device.
    for (const char* key : {"brightOverworld", "brightNether", "brightEnd", "brightCustom",
                            "brightUnknown", "nightStrength", "fadeSeconds", "adaptive", "dimOverworld",
                            "dimNether", "dimEnd", "dimCustom", "dimUnknown"}) {
        Settings probe;
        check(applyKey(probe, key, "1"), key);
    }

    return failures;
}
