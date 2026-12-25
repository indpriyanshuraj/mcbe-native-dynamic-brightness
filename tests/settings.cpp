// Host test for the settings shape: ranges, clamping and the menu key path.

#include <cstdio>

#include "dynbright/logging.hpp"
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

    // The table is the only mapping. Every key it lists must round-trip through the menu
    // path and be readable back, and the read must use the kind the table declares -
    // otherwise a setting is wired into some paths and not others, which is how the
    // logging switches ended up readable in the file and invisible in the menu.
    {
        Settings fresh;
        for (const auto& binding : KeyBindings) {
            const char* value = binding.kind == KeyBinding::Kind::Flag      ? "true"
                                : binding.kind == KeyBinding::Kind::Text    ? "auto"
                                : binding.kind == KeyBinding::Kind::Integer ? "2"
                                                                            : "7";
            check(applyKey(fresh, binding.key, value), "every listed key is accepted");
        }
        for (const auto& binding : KeyBindings) {
            switch (binding.kind) {
                case KeyBinding::Kind::Flag:
                    check(flagFor(fresh, binding.key), "a flag reads back what was written");
                    break;
                case KeyBinding::Kind::Number:
                    check(numberFor(fresh, binding.key) == 7.0f,
                          "a number reads back what was written");
                    break;
                case KeyBinding::Kind::Integer:
                    check(numberFor(fresh, binding.key) == 2.0f,
                          "an integer reads back what was written");
                    break;
                case KeyBinding::Kind::Text:
                    check(textFor(fresh, binding.key) == "auto",
                          "a text key reads back what was written");
                    break;
            }
        }
        check(!applyKey(fresh, "not_a_setting", "1"), "an unknown key is refused");
        check(numberFor(fresh, "adaptive") == 0.0f, "a flag key has no number");
        check(!flagFor(fresh, "brightOverworld"), "a numeric key has no flag");
        check(textFor(fresh, "adaptive").empty(), "a flag key has no text");
        // A typo in the file must not leave a dimension forced.
        Settings typo;
        check(applyKey(typo, "forceDimension", "overworldd"), "an unknown choice is accepted");
        check(typo.forceDimension == "auto", "an unknown choice falls back to auto");
    }

    // Logging rules, as pure functions: a rotation that needs two megabytes to happen is
    // not something a test can write its way to.
    {
        using namespace dynbright::logging;
        check(allowed(LevelWarn, LevelError), "an error passes a warn threshold");
        check(allowed(LevelWarn, LevelWarn), "the threshold is inclusive");
        check(!allowed(LevelWarn, LevelInfo), "info is hidden at a warn threshold");
        check(!allowed(LevelOff, LevelError), "off hides errors too");
        check(allowed(LevelDebug, LevelDebug), "debug is the top level");
        check(levelName(LevelError) == "E" && levelName(LevelInfo) == "I",
              "levels have single-letter names");

        check(!shouldRotate(0, 100), "an empty file never rotates");
        check(!shouldRotate(100, 100, 1000), "a line that fits does not rotate");
        check(shouldRotate(950, 100, 1000), "a line that would overflow rotates");
        check(!shouldRotate(RotateBytes, 0), "a zero-length line never triggers a rotation");
        check(shouldRotate(RotateBytes, 1), "a full file rotates on the next byte");
    }

    // The section resets must not reach outside their section.
    {
        Settings touched;
        touched.brightOverworld = 4.0f;
        touched.adaptive = true;
        touched.logLevel = 4;
        touched.forceDimension = "nether";

        Settings brightnessOnly = touched;
        resetBrightness(brightnessOnly);
        check(brightnessOnly.brightOverworld == Settings{}.brightOverworld,
              "resetBrightness restores the brightness");
        check(brightnessOnly.adaptive, "resetBrightness leaves adaptive alone");
        check(brightnessOnly.logLevel == 4, "resetBrightness leaves the log level alone");

        Settings adaptiveOnly = touched;
        resetAdaptive(adaptiveOnly);
        check(!adaptiveOnly.adaptive, "resetAdaptive turns adaptive off");
        check(adaptiveOnly.brightOverworld == 4.0f, "resetAdaptive keeps the brightness");
        check(adaptiveOnly.logLevel == 4, "resetAdaptive leaves the log level alone");

        Settings developerOnly = touched;
        resetDeveloper(developerOnly);
        check(developerOnly.logLevel == Settings{}.logLevel, "resetDeveloper restores the level");
        check(developerOnly.forceDimension == "auto", "resetDeveloper clears the overrides");
        check(developerOnly.adaptive, "resetDeveloper leaves adaptive alone");
        check(developerOnly.brightOverworld == 4.0f, "resetDeveloper keeps the brightness");
    }

    Settings defaults;
    check(defaults.brightOverworld == Settings{}.brightOverworld,
          "the default is whatever the struct declares");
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
    check(split.brightCustom == Settings{}.brightCustom, "setting unknown leaves custom alone");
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
