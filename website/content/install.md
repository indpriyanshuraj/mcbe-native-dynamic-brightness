# Install

## Which file

Two files are attached to every release. They are the same mod.

| File | Use it when |
|---|---|
| `DynamicBrightness.mcmod` | Your launcher installs mod packages. Carries the icon, name and version, and includes the settings menu. |
| `libDynamicBrightness.so` | Your launcher loads a library directly. No metadata and no menu: settings come from a config file. |

If you are not sure, take the `.mcmod`.

## Where your settings live

Settings are a file called `config.json` in the mod's own folder. It is written the first
time the mod loads, so if you want to edit it by hand, install the mod, launch the game
once, then look for it.

The menu, when your launcher has one, edits that same file. The file is the truth; the
menu is a way to reach it. That means:

- Editing the file while the game is closed always works.
- Deleting the file resets everything to defaults.
- A value the mod cannot use is ignored rather than accepted, so a typo falls back to the
  default instead of breaking something.

## Supported versions

Minecraft Bedrock on Android, 64-bit arm. The release notes list the game builds the
signatures were verified against. If your build is not listed, the mod will still load and
tell you in the log which build it thinks you are on.

## Uninstalling

Remove the mod's folder from your launcher. Brightness returns to vanilla the next time
you start the game, because the mod restores the game's own code when it is disabled.
