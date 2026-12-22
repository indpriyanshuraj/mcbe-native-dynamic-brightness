#pragma once

#include <string>

// The seam the optional menu layer talks through. It is a plain header on
// purpose: the menu target is the only consumer, and it must not pull core
// modules into its translation unit.

namespace dynbright::host {

// Called by the menu when the launcher toggles the module.
void setEnabled(bool enabled);

// The current on/off state, so a toggle button can act on the module rather than on its
// own value, which can start out of step with it.
bool isEnabled();

// Called when the keybind module reports a key press, so the same toggle the overlay
// button and the modules use is reachable from the keyboard.
void onKeybind(bool isDown);

// The menu hands these in at attach time. The host owns the on/off state and the settings,
// so the menu reacts to them instead of keeping a second copy that can drift.
void setEnabledChangedHook(void (*hook)(bool));
void setSettingsChangedHook(void (*hook)());

// Last values the tick saw, so a reset can re-apply with the real dimension instead of
// guessing and landing the Unknown value in the Overworld.
int lastDimension();
int lastDayTicks();
bool lastClockAvailable();

// One line describing which signatures resolved, built at load, for the menu's
// diagnostics row. Never empty: it says "unknown" before the first load.
const char* diagnosticsText();

// The About row: what this is and where to find it.
const char* aboutText();

// Menu registration outcome, written to the log file. The preloader logs its own
// rejections under a different tag, so without this a failed registration is silent
// everywhere a user can look.
void logMenuOutcome(const char* text);

// The saved value for a key, so the menu opens on what the file says rather than on the
// schema's defaults. The launcher has no API to push values in, so they arrive as each
// node's defaultValue at registration.
float settingsNumber(const char* key);
bool settingsFlag(const char* key);
std::string settingsText(const char* key);

// Called by the menu for a settings change. Values arrive as strings because
// that is what the launcher sends; parsing and clamping happen in the host.
void setConfigValue(const char* key, const char* value);

}  // namespace dynbright::host
