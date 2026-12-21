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

// Two modules, not one. The launcher can flip a module on and off without a restart, so
// the on/off switch gets its own module and the settings keep theirs: a user can turn the
// mod off from the overlay without the settings list disappearing with it.
constexpr const char* kSettingsId = "dynbright.settings";
constexpr const char* kToggleId = "dynbright.toggle";

// Both modules drive the same state, so each mirrors a change into the other. Without this
// the two switches would disagree the moment either one was used.
bool g_syncing = false;

void applyEnabled(bool enabled, const char* from) {
    dynbright::host::setEnabled(enabled);
    if (g_syncing) return;
    g_syncing = true;
    const char* other = std::string_view(from) == kSettingsId ? kToggleId : kSettingsId;
    pl::modmenu::setModuleEnabled(other, enabled);
    g_syncing = false;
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

std::string flag(const char* key) {
    return dynbright::host::settingsFlag(key) ? "true" : "false";
}

// The launcher has no API to push a value into a registered module, so a node's
// defaultValue is the only way the menu can open on the settings the file holds.
std::string slider(const char* id, const char* title, const char* description,
                   const char* min, const char* max, const char* step, const char* unit,
                   const char* value, const char* visibleWhen = nullptr) {
    std::string node = "{\"id\": \"" + std::string(id) + "\", \"title\": \"" + title +
                       "\", \"category\": \"brightness\", \"type\": \"sliderFloat\", " +
                       "\"minValue\": \"" + min + "\", \"maxValue\": \"" + max +
                       "\", \"step\": \"" + step + "\", \"defaultValue\": \"" + value + "\"";
    if (unit != nullptr) node += std::string(", \"unit\": \"") + unit + "\"";
    if (description != nullptr) node += std::string(", \"description\": \"") + description + "\"";
    if (visibleWhen != nullptr) {
        node += std::string(", \"visibleWhen\": [{\"key\": \"") + visibleWhen +
                "\", \"op\": \"truthy\"}]";
    }
    node += "}";
    return node;
}

std::string toggle(const char* id, const char* title, const char* description, const char* value) {
    std::string node = "{\"id\": \"" + std::string(id) + "\", \"title\": \"" + title +
                       "\", \"category\": \"adaptive\", \"type\": \"toggle\", " +
                       "\"defaultValue\": \"" + value + "\"";
    if (description != nullptr) node += std::string(", \"description\": \"") + description + "\"";
    node += "}";
    return node;
}

std::string dimChip(const char* id, const char* title, const char* key) {
    std::string node = "{\"id\": \"" + std::string(id) + "\", \"title\": \"" + title +
                       "\", \"category\": \"adaptive\", \"type\": \"toggle\", " +
                       "\"defaultValue\": \"" + flag(key) + "\"";
    node += ", \"visibleWhen\": [{\"key\": \"adaptive\", \"op\": \"truthy\"}]";
    node += "}";
    return node;
}

std::string info(const char* id, const char* title, const char* category, const std::string& text) {
    return "{\"id\": \"" + std::string(id) + "\", \"title\": \"" + title +
           "\", \"category\": \"" + category + "\", \"type\": \"info\", " +
           "\"description\": \"" + text + "\"}";
}

// Inverted on purpose: the launcher builds a button only while its module is enabled and
// starts it inactive, so the inactive slot carries the "on" icon.
const char* lightOnSvg = R"svg(<svg viewBox="0 0 64 64" xmlns="http://www.w3.org/2000/svg">
  <g fill="#FFD75E">
    <rect x="29" y="2" width="6" height="10"/><rect x="29" y="52" width="6" height="10"/>
    <rect x="2" y="29" width="10" height="6"/><rect x="52" y="29" width="10" height="6"/>
  </g>
  <rect x="22" y="30" width="20" height="4" fill="#FFD75E"/>
  <rect x="22" y="26" width="20" height="3" fill="#FFE9A3"/>
  <rect x="26" y="22" width="12" height="3" fill="#FFD75E"/>
</svg>)svg";

const char* lightOffSvg = R"svg(<svg viewBox="0 0 64 64" xmlns="http://www.w3.org/2000/svg">
  <g fill="#6A6A78">
    <rect x="29" y="2" width="6" height="10"/><rect x="29" y="52" width="6" height="10"/>
    <rect x="2" y="29" width="10" height="6"/><rect x="52" y="29" width="10" height="6"/>
  </g>
  <rect x="22" y="30" width="20" height="4" fill="#6A6A78"/>
  <rect x="22" y="26" width="20" height="3" fill="#8A8A98"/>
  <rect x="26" y="22" width="12" height="3" fill="#6A6A78"/>
</svg>)svg";

constexpr const char* kButtonId = "dynbright.overlay";

void attachOverlay(pl::mod::ModContext& context) {
    const bool registered = pl::modmenu::ButtonBuilder(kButtonId, "Dynamic Brightness")
            .moduleId(kToggleId)
            .modId(context.id())
            .behavior(pl::modmenu::ButtonBehavior::Toggle)
            .defaultVisible(true)
            .stylePreset(pl::modmenu::ButtonStylePreset::Accent)
            .styleColors(0x00000001, 0x00000001, 0x00000001)
            .sizeScale(1.0f, 1.0f)
            .svgIcon(lightOnSvg)
            .activeSvgIcon(lightOffSvg)
            .onEvent([](std::string_view, pl::modmenu::ButtonEvent event, float) {
                if (event != pl::modmenu::ButtonEvent::StateChanged) return;
                // Flips the module rather than reading the button's value: the two can
                // start out of step, and this way a tap always does something.
                applyEnabled(!dynbright::host::isEnabled(), kToggleId);
            })
            .registerButton();

    if (!registered) {
        context.logger().error("overlay button registration failed");
        return;
    }
    context.logger().info("overlay button registered");
}

std::string schemaJson() {
    const std::string diagnostics = dynbright::host::diagnosticsText();
    std::string nodes;
    auto add = [&nodes](const std::string& node) {
        if (!nodes.empty()) nodes += ",";
        nodes += node;
    };

    add(info("brightness_help", "How Brightness Works", "brightness",
             "A light level forced into the game's light getter. 15 matches vanilla exactly, "
             "2 is the dimmest value that is not darker than vanilla, and anything below 2 "
             "leaves the game alone. Used wherever the clock is not followed."));
    add(slider("brightOverworld", "Overworld", nullptr, "2", "15", "0.5", nullptr,
               number("brightOverworld").c_str()));
    add(slider("brightNether", "Nether", nullptr, "2", "15", "0.5", nullptr,
               number("brightNether").c_str()));
    add(slider("brightEnd", "The End", nullptr, "2", "15", "0.5", nullptr,
               number("brightEnd").c_str()));
    add(slider("brightCustom", "Custom",
               "Any dimension this mod does not recognise, such as one added by another mod.",
               "2", "15", "0.5", nullptr, number("brightCustom").c_str()));
    add(slider("brightUnknown", "Unknown",
               "Used when the game cannot report a dimension at all, which happens on builds "
               "where the dimension signature is missing. Kept separate from Custom: one is a "
               "dimension this mod does not know, the other is no answer.",
               "2", "15", "0.5", nullptr, number("brightUnknown").c_str()));
    add(toggle("adaptive", "Adaptive Brightness",
               "Adjusts brightness according to the in-game clock and restores normal lighting "
               "during the day.",
               flag("adaptive").c_str()));
    add(slider("nightStrength", "Night Brightness",
               "Brightness reached at deep night. The dimmest rampable value; anything lower "
               "has no range to fade across.",
               "3", "15", "0.5", nullptr, number("nightStrength").c_str(), "adaptive"));
    add(slider("fadeSeconds", "Fade Duration",
               "How long the fade takes after sunset and before sunrise. 0 switches instantly.",
               "0", "50", "5", " s", integer("fadeSeconds").c_str(), "adaptive"));
    add(info("dimensions", "Dimensions", "adaptive",
             "Where the clock is followed. Anywhere it is not, that dimension's own "
             "brightness applies instead."));
    add(dimChip("dimOverworld", "Overworld", "dimOverworld"));
    add(dimChip("dimNether", "Nether", "dimNether"));
    add(dimChip("dimEnd", "The End", "dimEnd"));
    add(dimChip("dimCustom", "Custom", "dimCustom"));
    add(dimChip("dimUnknown", "Unknown", "dimUnknown"));
    add(info("diagnostics", "Game Signatures", "interface", diagnostics));

    return "{\"categories\": ["
           "{\"id\": \"brightness\", \"title\": \"Brightness\", \"description\": "
           "\"A light level forced into the game's light getter\"},"
           "{\"id\": \"adaptive\", \"title\": \"Adaptive\", \"description\": "
           "\"Follow the world clock instead of the per-dimension brightness\"},"
           "{\"id\": \"interface\", \"title\": \"Interface\", \"description\": "
           "\"Diagnostics and the keybind\"}],"
           "\"defaultCategory\": \"brightness\","
           "\"nodes\": [" + nodes + "]}";
}

}  // namespace

void attach(pl::mod::ModContext& context) {
    pl::modmenu::ModuleBuilder settings(kSettingsId, "Dynamic Brightness Settings");
    settings.description("Brightness per dimension, adaptive day/night and the game "
                         "diagnostics. Switching the mod on and off lives in its own "
                         "module, so the overlay can toggle it without a restart.")
        .modId(context.id())
        .defaultEnabled(true)
        .hideInHudEditor(true)
        .onToggle([](std::string_view, bool enabled) { applyEnabled(enabled, kSettingsId); })
        .onConfigChanged([](std::string_view, std::string_view key, std::string_view value) {
            const std::string k(key);
            const std::string v(value);
            dynbright::host::setConfigValue(k.c_str(), v.c_str());
        });

    if (!settings.registerModule()) {
        context.logger().error("settings module registration failed; settings come from config.json only");
        return;
    }
    pl::modmenu::setConfigSchemaJson(kSettingsId, schemaJson());

    pl::modmenu::ModuleBuilder toggle(kToggleId, "Dynamic Brightness Toggle");
    toggle.description("Turns the brightness change on and off. Kept separate from the "
                       "settings so a launcher can switch it without a restart.")
        .modId(context.id())
        .defaultEnabled(true)
        .hideInHudEditor(true)
        .onToggle([](std::string_view, bool enabled) { applyEnabled(enabled, kToggleId); });

    if (!toggle.registerModule()) {
        context.logger().error("toggle module registration failed");
        return;
    }
    attachOverlay(context);
    context.logger().info("mod menu registered: settings and toggle");
}

}  // namespace dynbright::ui
