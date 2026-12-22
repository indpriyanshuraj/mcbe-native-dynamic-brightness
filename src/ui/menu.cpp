// Levi-style mod menu integration. Compiled only into the .mcmod target; the bare .so
// has no menu and reads config.json alone.

#include <pl/Logger.hpp>
#include <pl/Mod.hpp>
#include <pl/ModMenu.hpp>
#include <pl/ModMenuConfig.hpp>

#include <cstdio>
#include <string>
#include <string_view>

#include "../host/bridge.hpp"

namespace dynbright::ui {

namespace {

// The launcher can flip a module without a restart, so the on/off switch gets its own
// module: turning the mod off should not take the settings list with it.
constexpr const char* kSettingsId = "dynbright.settings";
constexpr const char* kToggleId = "dynbright.toggle";
constexpr const char* kButtonId = "dynbright.overlay";

// Sun, lit and unlit. Two states of one icon rather than two different pictures.
const char* sunOnSvg = R"svg(<svg viewBox="0 0 64 64" xmlns="http://www.w3.org/2000/svg">
    <g fill="#FFD75E">
        <rect x="29" y="1" width="6" height="11"/>
        <rect x="29" y="52" width="6" height="11"/>
        <rect x="1" y="29" width="11" height="6"/>
        <rect x="52" y="29" width="11" height="6"/>
        <rect x="29" y="1" width="6" height="11" transform="rotate(45 32 32)"/>
        <rect x="29" y="1" width="6" height="11" transform="rotate(135 32 32)"/>
        <rect x="29" y="1" width="6" height="11" transform="rotate(225 32 32)"/>
        <rect x="29" y="1" width="6" height="11" transform="rotate(315 32 32)"/>
    </g>
    <circle cx="32" cy="32" r="14" fill="#FFD75E" stroke="#373737" stroke-width="2"/>
    <path fill="#373737" d="M27,24 H37 V27 H30 V31 H35 V34 H30 V40 H27 Z"/>
</svg>)svg";

const char* sunOffSvg = R"svg(<svg viewBox="0 0 64 64" xmlns="http://www.w3.org/2000/svg">
    <g fill="#8B8B8B">
        <rect x="29" y="1" width="6" height="11"/>
        <rect x="29" y="52" width="6" height="11"/>
        <rect x="1" y="29" width="11" height="6"/>
        <rect x="52" y="29" width="11" height="6"/>
        <rect x="29" y="1" width="6" height="11" transform="rotate(45 32 32)"/>
        <rect x="29" y="1" width="6" height="11" transform="rotate(135 32 32)"/>
        <rect x="29" y="1" width="6" height="11" transform="rotate(225 32 32)"/>
        <rect x="29" y="1" width="6" height="11" transform="rotate(315 32 32)"/>
    </g>
    <circle cx="32" cy="32" r="14" fill="#8B8B8B" stroke="#373737" stroke-width="2"/>
    <path fill="#373737" d="M27,24 H37 V27 H30 V31 H35 V34 H30 V40 H27 Z"/>
</svg>)svg";

// The host owns the state. These two hooks are the only place the menu mirrors it, so a
// toggle, a keybind, the overlay button and a reset cannot each drift their own way.
std::string g_pendingSchema;

void onEnabledChanged(bool enabled) {
    pl::modmenu::setModuleEnabled(kSettingsId, enabled);
    pl::modmenu::setModuleEnabled(kToggleId, enabled);
}

std::string number(const char* key) {
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%.1f",
                  static_cast<double>(dynbright::host::settingsNumber(key)));
    return buffer;
}

std::string integer(const char* key) {
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%d",
                  static_cast<int>(dynbright::host::settingsNumber(key)));
    return buffer;
}

std::string text(const char* key) { return dynbright::host::settingsText(key); }

std::string flag(const char* key) {
    return dynbright::host::settingsFlag(key) ? "true" : "false";
}

// Built through ConfigSchemaBuilder rather than by hand: the preloader validates the JSON
// and rejects it silently from the mod's point of view, so anything hand-written is one
// renamed field away from a module that shows no settings at all.
std::string schemaJson();

void onSettingsChanged() {
    // Rebuilding the schema is how a change reaches the launcher: there is no call that
    // pushes a value, but setConfigSchemaJson accepts revisions.
    g_pendingSchema = schemaJson();
    pl::modmenu::setConfigSchemaJson(kSettingsId, g_pendingSchema);
    // A new revision makes the launcher rebuild the page, and a rebuilt page takes its
    // switch from what was registered - so re-assert the host's state or moving a slider
    // can flip the toggle back.
    pl::modmenu::setModuleEnabled(kSettingsId, dynbright::host::isEnabled());
    pl::modmenu::setModuleEnabled(kToggleId, dynbright::host::isEnabled());
}

std::string schemaJson() {
    using namespace pl::modmenu;

    ConfigSchemaBuilder schema;
    schema.defaultCategory("brightness")
            .category("brightness", "Brightness", "How bright the world becomes")
            .category("adaptive", "Adaptive", "Follow the world clock instead of a fixed value")
            .category("control", "Control", "Keybind")
            .category("developer", "Developer options", "Logging and diagnostics")
            .category("about", "About", "What this is and where to find it");

    auto node = [](const char* key, const char* title, const char* category,
                   ConfigControlTypeV2 type) {
        ConfigNodeV2 value;
        value.id = key;
        value.key = key;
        value.title = title;
        value.category = category;
        value.type = type;
        return value;
    };

    // currentValue, not just defaultValue: the launcher resolves a control's value as
    // runtime value, then currentValue, then defaultValue. With only the default set, every
    // reopen showed 15 again while the mod kept the value it had applied.
    const auto setCurrent = [](pl::modmenu::ConfigNodeV2& node, const std::string& value) {
        node.defaultValue = value;
        node.currentValue = value;
        node.hasCurrentValue = true;
    };

    auto help = node("brightness_help", "How Brightness Works", "brightness",
                     ConfigControlTypeV2::Info);
    help.key.clear();
    help.description = "The light level this mod forces into the game's light getter, from "
                       "0 to 15. 15 is fully lit everywhere; every step down is dimmer, and 0 "
                       "is black. This replaces the game's own per-block lighting, so there is "
                       "no setting here that reproduces it - turn the mod off for that. Used "
                       "wherever the clock is not followed.";
    schema.node(std::move(help));

    const auto addSlider = [&](const char* key, const char* title, const char* description) {
        auto slider = node(key, title, "brightness", ConfigControlTypeV2::SliderFloat);
        slider.minValue = "0";
        slider.maxValue = "15";
        slider.step = "0.5";
        setCurrent(slider, number(key));
        slider.description = description;
        schema.node(std::move(slider));
    };
    addSlider("brightOverworld", "Overworld",
              "Brightness in the Overworld. 15 is fully lit, 0 is black.");
    addSlider("brightNether", "Nether",
              "Brightness in the Nether. 15 is fully lit, 0 is black.");
    addSlider("brightEnd", "The End",
              "Brightness in the End. 15 is fully lit, 0 is black.");
    addSlider("brightCustom", "Custom",
              "For dimensions this mod can identify but does not recognise by name, such as "
              "one added by another mod.");
    addSlider("brightUnknown", "Unknown",
              "Used when the mod cannot tell which dimension you are in at all. If every "
              "dimension ends up on this value, the mod is not detecting dimensions on your "
              "game build.");

    auto resetBrightness = node("resetBrightness", "Reset Brightness", "brightness",
                                ConfigControlTypeV2::Button);
    resetBrightness.description = "Puts every dimension back to 15. Does not touch the "
                                  "adaptive options.";
    resetBrightness.actionValue = "true";
    schema.node(std::move(resetBrightness));

    auto adaptive = node("adaptive", "Adaptive Brightness", "adaptive",
                         ConfigControlTypeV2::Toggle);
    setCurrent(adaptive, flag("adaptive"));
    adaptive.description = "Adjusts brightness according to the in-game clock and restores "
                           "normal lighting during the day.";
    schema.node(std::move(adaptive));

    auto night = node("nightStrength", "Night Brightness", "adaptive",
                      ConfigControlTypeV2::SliderFloat);
    night.minValue = "0";
    night.maxValue = "15";
    night.step = "0.5";
    setCurrent(night, number("nightStrength"));
    night.description = "Brightness reached at deep night. The fade travels from the "
                        "dimension's own value to this one, so lower means a darker night.";
    night.visibleWhen = {{"adaptive", ConfigConditionOpV2::Truthy, {}}};
    schema.node(std::move(night));

    auto fade = node("fadeSeconds", "Fade Duration", "adaptive",
                     ConfigControlTypeV2::SliderInt);
    fade.minValue = "0";
    fade.maxValue = "50";
    fade.step = "5";
    fade.unit = " s";
    setCurrent(fade, integer("fadeSeconds"));
    fade.description = "How long the fade takes after sunset and before sunrise. "
                       "0 switches instantly.";
    fade.visibleWhen = {{"adaptive", ConfigConditionOpV2::Truthy, {}}};
    schema.node(std::move(fade));

    auto resetAdaptive = node("resetAdaptive", "Reset Adaptive", "adaptive",
                              ConfigControlTypeV2::Button);
    resetAdaptive.description = "Turns adaptive off and restores the night value, the fade "
                                "and the dimension chips. Your brightness values are kept.";
    resetAdaptive.actionValue = "true";
    schema.node(std::move(resetAdaptive));

    auto dims = node("dimensions", "Dimensions", "adaptive",
                     ConfigControlTypeV2::ToggleGroup);
    dims.key.clear();
    dims.section = "dimensions";
    dims.choiceStyle = ConfigChoiceStyleV2::Chips;
    dims.description = "Where the clock is followed. Anywhere it is not, that dimension's own "
                       "brightness applies instead.";
    dims.visibleWhen = {{"adaptive", ConfigConditionOpV2::Truthy, {}}};
    dims.options = {
        {"overworld", "Overworld", {}, "dimOverworld"},
        {"nether", "Nether", {}, "dimNether"},
        {"end", "The End", {}, "dimEnd"},
        {"custom", "Custom", {}, "dimCustom"},
        {"unknown", "Unknown", {}, "dimUnknown"},
    };
    schema.node(std::move(dims));

    auto level = node("logLevel", "Log Level", "developer", ConfigControlTypeV2::SliderInt);
    level.minValue = "0";
    level.maxValue = "4";
    level.step = "1";
    setCurrent(level, integer("logLevel"));
    level.description = "0 off, 1 errors only, 2 errors and warnings, 3 adds the startup "
                        "summary, 4 adds per-tick detail. 2 is the default: quiet, but it "
                        "still says what went wrong.";
    schema.node(std::move(level));

    auto forceDimension = node("forceDimension", "Force Dimension", "developer",
                               ConfigControlTypeV2::Choice);
    forceDimension.choiceStyle = ConfigChoiceStyleV2::Segmented;
    setCurrent(forceDimension, text("forceDimension"));
    forceDimension.description = "Pretend to be in a given dimension. Auto uses what the game "
                                 "reports. Lets the per-dimension values be checked without "
                                 "walking through a portal.";
    forceDimension.options = {{"auto", "Auto", {}, {}}, {"overworld", "Overworld", {}, {}},
                              {"nether", "Nether", {}, {}}, {"end", "End", {}, {}},
                              {"custom", "Custom", {}, {}}, {"unknown", "Unknown", {}, {}}};
    schema.node(std::move(forceDimension));

    auto forceClock = node("forceClock", "Force Clock", "developer",
                           ConfigControlTypeV2::Choice);
    forceClock.choiceStyle = ConfigChoiceStyleV2::Segmented;
    setCurrent(forceClock, text("forceClock"));
    forceClock.description = "Pretend it is a given time of day, or that the clock cannot be "
                             "read. Auto uses the game's clock. Lets the fade be checked "
                             "without waiting for sunset.";
    forceClock.options = {{"auto", "Auto", {}, {}}, {"day", "Day", {}, {}},
                          {"night", "Night", {}, {}},
                          {"unavailable", "No clock", {}, {}}};
    schema.node(std::move(forceClock));

    auto logcat = node("logToLogcat", "Log to logcat", "developer", ConfigControlTypeV2::Toggle);
    setCurrent(logcat, flag("logToLogcat"));
    logcat.description = "Writes to Android's log, which a launcher log viewer only shows "
                         "once it stops filtering to its own process. Off silences it.";
    schema.node(std::move(logcat));

    auto logFile = node("logToFile", "Log to file", "developer", ConfigControlTypeV2::Toggle);
    setCurrent(logFile, flag("logToFile"));
    logFile.description = "Writes DynamicBrightness.log next to config.json. This is the one "
                          "you can read on the phone.";
    schema.node(std::move(logFile));

    auto diagnostics = node("diagnostics", "Game Signatures", "developer",
                            ConfigControlTypeV2::Info);
    diagnostics.key.clear();
    diagnostics.description = dynbright::host::diagnosticsText();
    schema.node(std::move(diagnostics));

    auto deleteLogs = node("deleteLogs", "Delete Logs", "developer",
                           ConfigControlTypeV2::Button);
    deleteLogs.description = "Removes DynamicBrightness.log from the mod folder. Useful when "
                             "a log has grown and you want a clean run to compare against.";
    deleteLogs.actionValue = "true";
    schema.node(std::move(deleteLogs));

    auto resetDeveloper = node("resetDeveloper", "Reset Developer Options", "developer",
                               ConfigControlTypeV2::Button);
    resetDeveloper.description = "Puts the log level, both sinks and the debug overrides back "
                                 "to their defaults, leaving your brightness alone.";
    resetDeveloper.actionValue = "true";
    schema.node(std::move(resetDeveloper));

    auto resetAll = node("resetAll", "Reset All Settings", "developer",
                         ConfigControlTypeV2::Button);
    resetAll.description = "Puts every setting back to its default, including the adaptive "
                           "options and these logging switches.";
    resetAll.actionValue = "true";
    schema.node(std::move(resetAll));

    auto keybind = node("keybind", "Toggle Keybind", "control", ConfigControlTypeV2::Keybind);
    keybind.description = "A key that turns the brightness change on and off.";
    schema.node(std::move(keybind));

    auto about = node("about", "Dynamic Brightness", "about", ConfigControlTypeV2::Info);
    about.key.clear();
    about.description = dynbright::host::aboutText();
    schema.node(std::move(about));

    return schema.toJson();
}

void attachOverlay(pl::mod::ModContext& context) {
    // The launcher builds this button only while its module is enabled and starts it
    // inactive, so the inactive slot carries the lit icon and "active" means off here.
    const bool registered = pl::modmenu::ButtonBuilder(kButtonId, "Dynamic Brightness")
            .moduleId(kToggleId)
            .modId(context.id())
            .behavior(pl::modmenu::ButtonBehavior::Toggle)
            .defaultVisible(true)
            .stylePreset(pl::modmenu::ButtonStylePreset::Accent)
            .styleColors(0x00000001, 0x00000001, 0x00000001)
            .sizeScale(1.0f, 1.0f)
            .svgIcon(sunOnSvg)
            .activeSvgIcon(sunOffSvg)
            .onEvent([](std::string_view, pl::modmenu::ButtonEvent event, float) {
                if (event != pl::modmenu::ButtonEvent::StateChanged) return;
                // Flips the module rather than reading the button's value: the two can
                // start out of step, and this way a tap always does something.
                dynbright::host::setEnabled(!dynbright::host::isEnabled());
            })
            .registerButton();

    if (!registered) {
        context.logger().error("overlay button registration failed");
        return;
    }
    context.logger().info("overlay button registered");
}

}  // namespace

void attach(pl::mod::ModContext& context) {
    dynbright::host::setEnabledChangedHook(&onEnabledChanged);
    dynbright::host::setSettingsChangedHook(&onSettingsChanged);
    pl::modmenu::ModuleBuilder settings(kSettingsId, "Dynamic Brightness Settings");
    settings.description("Brightness per dimension, adaptive day/night and the game "
                         "diagnostics. Switching the mod on and off lives in its own module.")
        .modId(context.id())
        .defaultEnabled(true)
        .hideInHudEditor(true)
        .onToggle([](std::string_view, bool enabled) { dynbright::host::setEnabled(enabled); })
        .onConfigChanged([](std::string_view, std::string_view key, std::string_view value) {
            const std::string k(key);
            const std::string v(value);
            dynbright::host::setConfigValue(k.c_str(), v.c_str());
        });

    if (!settings.registerModule()) {
        context.logger().error("settings module registration failed");
        dynbright::host::logMenuOutcome("settings module registration FAILED");
        return;
    }
    dynbright::host::logMenuOutcome("settings module registered");
    // The result matters: a rejected schema leaves the module with only the legacy entries
    // above, and the rejection itself is logged under the preloader's tag, where a user
    // would never look.
    const bool schemaAccepted = pl::modmenu::setConfigSchemaJson(kSettingsId, schemaJson());
    context.logger().info("settings schema accepted: {}", schemaAccepted ? "yes" : "no");

    pl::modmenu::ModuleBuilder toggle(kToggleId, "Dynamic Brightness Toggle");
    toggle.description("Turns the brightness change on and off, without a restart.")
        .modId(context.id())
        .defaultEnabled(true)
        .hideInHudEditor(true)
        .onToggle([](std::string_view, bool enabled) { dynbright::host::setEnabled(enabled); })
        .onKeybind([](std::string_view, std::string_view, bool isDown) {
            dynbright::host::onKeybind(isDown);
        });

    if (!toggle.registerModule()) {
        context.logger().error("toggle module registration failed");
        dynbright::host::logMenuOutcome("toggle module registration FAILED");
        return;
    }
    dynbright::host::logMenuOutcome("toggle module registered");

    attachOverlay(context);
    dynbright::host::logMenuOutcome("mod menu registered: settings and toggle");
    context.logger().info("mod menu registered: settings and toggle");
}

}  // namespace dynbright::ui
