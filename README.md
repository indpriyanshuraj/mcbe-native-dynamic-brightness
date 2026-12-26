# Dynamic Brightness

[![License: Apache-2.0](https://img.shields.io/badge/license-Apache--2.0-blue.svg)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Android-3ddc84.svg)](#requirements)
[![Status](https://img.shields.io/badge/status-pre--release-orange.svg)](#status)
[![Minecraft](https://img.shields.io/badge/Minecraft%20Bedrock-1.26.40%20%E2%80%93%201.26.71-62b47a.svg)](#requirements)
[![Discussions](https://img.shields.io/badge/discussions-open-8a2be2.svg)](https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/discussions)
[![Website](https://img.shields.io/badge/docs-website-ffd75e.svg)](https://indpriyanshuraj.github.io/mcbe-native-dynamic-brightness/)
[![LeviMC](https://img.shields.io/badge/LeviMC-catalogue-4c8bf5.svg)](https://levimc.org/mods/github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/)

A native Android mod for Minecraft Bedrock that controls world brightness: a light
level per dimension from 0 to 15, and an adaptive mode that follows the in-game
clock instead of switching the moment it gets dark.

15 is fully lit, 0 is black, and every step between is dimmer than the one above.
The mod replaces the game's own light rather than adding to it, so turning it off
is how you get the game's normal shading back.

![Dynamic Brightness](assets/banner.png)

**Where to find it**

| | |
|---|---|
| Website | <https://indpriyanshuraj.github.io/mcbe-native-dynamic-brightness/> — install, settings and troubleshooting, written for people using the mod |
| Downloads | [Releases](https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases) |
| Catalogue | <https://levimc.org/mods/github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/> |
| Source | this repository |
| Questions | [Discussions](https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/discussions) — anything that is not a defect |

## Status

**0.1.0 — first prerelease.** The mod installs, loads, and changes brightness on a
device: the sliders, the toggle module and the overlay button are confirmed
working. The adaptive fade, per-dimension switching and the keybind have not been
exercised yet. While this is 0.x, prereleases get no support commitment:
see [SUPPORT.md](SUPPORT.md). If it misbehaves, the log says which game signature
failed, and the diagnostics row in the menu shows the same thing.

## Features

| | |
|---|---|
| Brightness per dimension | Overworld, Nether, End and Custom, each a light level from 2 to 15 |
| Adaptive brightness | Follows the in-game clock, with a fade of 0 to 50 seconds |
| Night brightness | A separate value for deep night, so the fade lands where you want |
| Dimension chips | Follow the clock only in the dimensions you choose |
| Works without a menu | The bare `.so` reads `config.json` and needs no launcher menu |

Brightness is a light level, not a multiplier: 15 is full brightness and matches
the game's own, 2 is the dimmest value that is not darker than vanilla, and
anything below 2 leaves the game untouched.

## Where this comes from

The brightness module was written for
[BedrockTools](https://github.com/QYCottage/BedrockTools) and contributed there
first. This repository is the standalone version, which allows deeper changes
than a shared mod can carry: its own build flags, its own release cadence, and
behaviour that would not fit upstream.

Signatures and SDK accessors still come from BedrockTools. When a game update
breaks one, the fix lands there and is pulled in here, so the two stay in step
on the parts that touch the game.

## Requirements

- Minecraft Bedrock on Android, 64-bit arm: 1.26.40 through 1.26.71
- A launcher that loads native mods, such as
  [LeviLauncher](https://github.com/LiteLDev/LeviLauncher-Android)

## Install

Both artifacts are on the [releases page](https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases).
They are the same code; pick by what your launcher can take.

| File | Use it when |
|---|---|
| `DynamicBrightness.mcmod` | Your launcher installs mod packages. Carries the icon, the name and the version, and includes the settings menu. |
| `libDynamicBrightness.so` | Your launcher loads a library directly. No metadata, no menu: settings come from `config.json`. |

GitHub shows a SHA-256 digest on each asset, so you can check what you downloaded
without a separate checksums file.

Settings live in `config.json` in the mod folder and are created on first run. The
menu, when your launcher has one, edits that same file — it is the source of
truth, not a cache of it.

## Documentation

The docs are published at
**<https://indpriyanshuraj.github.io/mcbe-native-dynamic-brightness/>**, built from
`website/content/` at publish time:

| Page | What it covers |
|---|---|
| [Install](https://indpriyanshuraj.github.io/mcbe-native-dynamic-brightness/install.html) | Which file to download, and where your settings live |
| [Settings](https://indpriyanshuraj.github.io/mcbe-native-dynamic-brightness/settings.html) | Every setting, the ranges, and what the numbers mean |
| [Troubleshooting](https://indpriyanshuraj.github.io/mcbe-native-dynamic-brightness/troubleshooting.html) | How to read the log, and what to send in a bug report |
| [Changelog](https://indpriyanshuraj.github.io/mcbe-native-dynamic-brightness/changelog.html) | What changed in each release |
| [Roadmap](https://indpriyanshuraj.github.io/mcbe-native-dynamic-brightness/roadmap.html) | What is planned, and what is deliberately not |

Questions belong in
[Discussions](https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/discussions).

## Project

| | |
| --- | --- |
| Contributing | [CONTRIBUTING.md](CONTRIBUTING.md) |
| AI policy | [AI_POLICY.md](AI_POLICY.md) |
| Agent rules | [AGENTS.md](AGENTS.md) |
| Code of Conduct | [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md) |
| Security policy | [SECURITY.md](SECURITY.md) |
| Accessibility | [ACCESSIBILITY.md](ACCESSIBILITY.md) |
| Support | [SUPPORT.md](SUPPORT.md) |
| Changelog | [CHANGELOG.md](CHANGELOG.md) |
| Attribution | [NOTICE.txt](NOTICE.txt) |

Bugs and feature requests go through the issue forms. Questions belong in
Discussions. Security problems go through private reporting, never a public
issue.

## Licence

Apache-2.0 for this project, with the portions derived from BedrockTools kept
under MIT. See [LICENSE](LICENSE) and [LICENSES/MIT.txt](LICENSES/MIT.txt).
BedrockTools is copyright (c) 2026
RadiantByte; see [NOTICE.txt](NOTICE.txt).
