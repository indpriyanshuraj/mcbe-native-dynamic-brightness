// Levi-style mod menu integration. Compiled only into the .mcmod target; the
// bare .so has no menu and reads config.json alone.

#include <pl/Logger.hpp>
#include <pl/Mod.hpp>
#include <pl/ModMenu.hpp>
#include <pl/ModMenuConfig.hpp>

#include <string>
#include <string_view>

#include "../host/bridge.hpp"

namespace dynbright::ui {

namespace {

constexpr const char* kModuleId = "dynbright.brightness";

std::string schemaJson() {
    // The diagnostics row is filled at registration, so a user can report which
    // signature failed without pulling logcat.
    const std::string diagnostics = dynbright::host::diagnosticsText();
    return R"({
  "categories": [
    {"id": "brightness", "title": "Brightness", "description": "A light level forced into the game's light getter"},
    {"id": "adaptive", "title": "Adaptive", "description": "Follow the world clock instead of the per-dimension brightness"},
    {"id": "interface", "title": "Interface", "description": "Overlay button and keybind"}
  ],
  "defaultCategory": "brightness",
  "nodes": [
    {"id": "brightness_help", "title": "How Brightness Works", "category": "brightness", "type": "info",
     "description": "15 is full brightness and matches the old behaviour; 2 is the dimmest value that is not darker than vanilla. Used wherever the clock is not followed."},
    {"id": "brightOverworld", "title": "Overworld", "category": "brightness", "type": "sliderFloat",
     "minValue": "2", "maxValue": "15", "step": "0.5", "defaultValue": "15"},
    {"id": "brightNether", "title": "Nether", "category": "brightness", "type": "sliderFloat",
     "minValue": "2", "maxValue": "15", "step": "0.5", "defaultValue": "15"},
    {"id": "brightEnd", "title": "The End", "category": "brightness", "type": "sliderFloat",
     "minValue": "2", "maxValue": "15", "step": "0.5", "defaultValue": "15"},
    {"id": "brightCustom", "title": "Custom", "category": "brightness", "type": "sliderFloat",
     "minValue": "2", "maxValue": "15", "step": "0.5", "defaultValue": "15",
     "description": "Any dimension this mod does not recognise, such as one added by another mod."},
    {"id": "brightUnknown", "title": "Unknown", "category": "brightness", "type": "sliderFloat",
     "minValue": "2", "maxValue": "15", "step": "0.5", "defaultValue": "15",
     "description": "Used when the game cannot report a dimension at all, which happens on builds where the dimension signature is missing. Kept separate from Custom: one is a dimension this mod does not know, the other is no answer."},
    {"id": "adaptive", "title": "Adaptive Brightness", "category": "adaptive", "type": "toggle",
     "description": "Adjusts brightness according to the in-game clock and restores normal lighting during the day."},
    {"id": "nightStrength", "title": "Night Brightness", "category": "adaptive", "type": "sliderFloat",
     "minValue": "3", "maxValue": "15", "step": "0.5", "defaultValue": "15",
     "visibleWhen": [{"key": "adaptive", "op": "truthy"}]},
    {"id": "fadeSeconds", "title": "Fade Duration", "category": "adaptive", "type": "sliderInt",
     "minValue": "0", "maxValue": "50", "step": "5", "unit": " s", "defaultValue": "50",
     "visibleWhen": [{"key": "adaptive", "op": "truthy"}]},
    {"id": "diagnostics", "title": "Game Signatures", "category": "interface", "type": "info",
     "description": ")" + diagnostics + R"("}
  ]
})";
}

}  // namespace

void attach(pl::mod::ModContext& context) {
    pl::modmenu::ModuleBuilder builder(kModuleId, "Dynamic Brightness");
    builder.description("Adjusts world brightness with optional time-based control.")
        .modId(context.id())
        .defaultEnabled(false)
        .hideInHudEditor(true)
        .onToggle([](std::string_view, bool enabled) { dynbright::host::setEnabled(enabled); })
        .onConfigChanged([](std::string_view, std::string_view key, std::string_view value) {
            dynbright::host::setConfigValue(std::string(key).c_str(), std::string(value).c_str());
        });

    if (!builder.registerModule()) {
        context.logger().error("mod menu registration failed; settings come from config.json only");
        return;
    }
    pl::modmenu::setConfigSchemaJson(kModuleId, schemaJson());
    context.logger().info("mod menu registered");
}

}  // namespace dynbright::ui
