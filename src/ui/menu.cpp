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

constexpr const char* kModuleId = "dynbright.brightness";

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

std::string info(const char* id, const char* title, const char* category, const std::string& text) {
    return "{\"id\": \"" + std::string(id) + "\", \"title\": \"" + title +
           "\", \"category\": \"" + category + "\", \"type\": \"info\", " +
           "\"description\": \"" + text + "\"}";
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
    pl::modmenu::ModuleBuilder builder(kModuleId, "Dynamic Brightness");
    builder.description("Adjusts world brightness with optional time-based control.")
        .modId(context.id())
        .defaultEnabled(true)
        .hideInHudEditor(true)
        .onToggle([](std::string_view, bool enabled) { dynbright::host::setEnabled(enabled); })
        .onConfigChanged([](std::string_view, std::string_view key, std::string_view value) {
            const std::string k(key);
            const std::string v(value);
            dynbright::host::setConfigValue(k.c_str(), v.c_str());
        });

    if (!builder.registerModule()) {
        context.logger().error("mod menu registration failed; settings come from config.json only");
        return;
    }
    pl::modmenu::setConfigSchemaJson(kModuleId, schemaJson());
    context.logger().info("mod menu registered");
}

}  // namespace dynbright::ui
