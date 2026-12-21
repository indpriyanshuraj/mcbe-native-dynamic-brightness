# Troubleshooting

## Nothing changed

Check, in this order:

1. **Is the module enabled?** In the menu, or in `config.json` if you have no menu.
2. **Is the brightness at 15?** 15 is the game's own brightness, so the mod writes the
   original code back. Lower it to 8 and look again.
3. **Read the log.** The mod writes a few lines at startup, and they answer most questions
   on their own.

## Reading the log

The mod logs through Android's own logging, so it shows up wherever you read logcat —
`adb logcat`, or the log viewer your launcher provides. Everything is tagged with the mod's
name, so one filter is enough:

```
adb logcat | grep DynamicBrightness
```

The line worth copying is the one that starts with `[dynbright]`:

```
[dynbright] build=1.26.71 confidence=inferred source=signature-set signatures=4/4 light=0x... tick=0x...
```

That single line carries the build the mod detected, how sure it is, and whether all four
signatures resolved. It is the first thing to include in a bug report.

The lines around it say more:

The first line names the version and the settings:

```
Dynamic Brightness 0.1.0-rc1 for Minecraft 1.26.71, ... loaded: Overworld 15.0, adaptive off
```

The second names the build it identified and how sure it is:

```
build 1.26.71 · inferred via signature-set · 4/4 signatures
```

| What it says | What it means |
|---|---|
| `exact` | A build-identifying pattern matched. Highest confidence. |
| `inferred` | Exactly one signature set fully matched. Normal and good. |
| `ambiguous` | More than one set matched; the newest was used. Report it. |
| `partial` | Some signatures were missing. The named ones are the problem. |

Then one line per signature, `(ok)` or `(missing)`. A `(missing)` line names exactly what
did not resolve, which is the single most useful thing in a bug report.

## It will not load at all

- Confirm you are on Android, 64-bit arm.
- Confirm your launcher installs `.mcmod` files, or use the `.so` instead.
- Check the game version is one the release notes list.

## Adaptive does nothing

Adaptive needs the game's clock. If the log says `Time` is missing, this build's clock
function moved and the mod cannot read it. Fixed brightness still works.

## Per-dimension values do not change anything

Same cause, different signature: if `BlockSourceGetDimensionId` is missing, every dimension
uses the Unknown value. That is expected on game builds older than 1.26.70.

## Reporting a bug

Include:

- the game version, as the launcher shows it
- the mod version
- the log lines from startup, especially the `build ...` line and any `(missing)` lines
- what you expected and what happened

Open an issue at
<https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/issues>.
