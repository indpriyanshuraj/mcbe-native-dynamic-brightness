#pragma once

// The seam the optional menu layer talks through. It is a plain header on
// purpose: the menu target is the only consumer, and it must not pull core
// modules into its translation unit.

namespace dynbright::host {

// Called by the menu when the launcher toggles the module.
void setEnabled(bool enabled);

// One line describing which signatures resolved, built at load, for the menu's
// diagnostics row. Never empty: it says "unknown" before the first load.
const char* diagnosticsText();

// Called by the menu for a settings change. Values arrive as strings because
// that is what the launcher sends; parsing and clamping happen in the host.
void setConfigValue(const char* key, const char* value);

}  // namespace dynbright::host
