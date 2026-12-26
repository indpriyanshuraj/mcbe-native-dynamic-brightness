# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

Releases are cut from `main`. Each release section is generated from the
`Unreleased` block below, so entries belong under the heading that matches the
change: `Added`, `Changed`, `Deprecated`, `Removed`, `Fixed`, `Security`.

## [Unreleased]

## [0.1.1-rc.10] - 2026-12-26

### Added

- `sitemap.xml` and `llms.txt` on the site. The sitemap lists the six pages; `llms.txt`
  is a short plain-text index for a model reading the site, with the supported builds and
  the 0-to-15 scale in it.
- `AI_POLICY.md`: disclosure is required, and the trailer is the disclosure.
  `Assisted-by:` for any tool-assisted change, `Co-authored-by:` as well when the tool has
  a GitHub account, because that is where GitHub shows it. Linked from the README, from
  AGENTS.md and from CONTRIBUTING.md.
- AGENTS.md now says the same thing in its own words, and CONTRIBUTING.md lists the
  trailer next to the sign-off rule.

### Changed

- SECURITY.md says plainly that AI is allowed to help find a problem and not to be the
  reason a report is sent. Invented advisories, scanner output with no path through this
  code, speculative severity and mass-submitted forms are rejected without a reply, and the
  policy notes there is no bug bounty to claim.

## [0.1.1-rc.9] - 2026-12-25

### Changed

- Logs live in a `logs/` folder beside the config, and the file rotates at 2 MB instead of
  being deleted. Truncating threw away the run before the failure, which is usually the one
  worth keeping. The last five rotated files stay; older ones are removed.
- "Delete Logs" clears the folder and the old file an earlier build left beside the config.

### Added

- The logging rules are a header, so they can be tested: the level gate, the level names and
  the rotation decision are pure functions, and the tests cover them along with the three
  section resets.

## [0.1.1-rc.8] - 2026-12-22

### Added

- **Log Level** in Developer options: 0 off, 1 errors, 2 errors and warnings, 3 adds the
  startup summary, 4 adds per-tick detail. It filters both sinks, so the file can be quiet
  without turning logging off.
- **Force Dimension**: auto, Overworld, Nether, End, Custom or Unknown. The value is
  substituted before brightness is chosen, so per-dimension settings can be checked without
  walking through a portal.
- **Force Clock**: auto, day, night or no clock, so the fade can be watched without waiting
  for sunset.
- **Reset Adaptive** on the adaptive page and **Reset Developer Options** in the developer
  page, alongside the existing Reset Brightness and Reset All.

### Changed

- The legacy config entries are gone. A module needs only one of four things for the
  launcher to give it a page, and `config_schema_revision > 0` is one of them - so the V2
  schema alone should be enough. This build proves it or disproves it, and the log says
  which: `settings schema accepted: yes|no`.
- After every schema push the module state is re-asserted from the host. A new revision
  makes the launcher rebuild the page, and a rebuilt page takes its switch from what was
  registered - which is how moving a slider could flip the toggle.

## [0.1.1-rc.7] - 2026-12-22

### Changed

- Signature scanning reads the game's executable segments **once** instead of once per
  build. The old loop resolved every set to decide exact versus range, which is twenty
  passes for five builds and four hundred for a hundred. Cost no longer depends on how many
  builds are compiled in, so adding one costs nothing at load.
- Patterns are pre-compiled by the generator: literal bytes, a bit-packed mask, and a
  per-pattern anchor byte chosen for rarity across all patterns. The runtime parses
  nothing, builds nothing, and reads a constexpr table.
- A 256-entry bucket index by anchor byte is precomputed too, so the scan skips every
  position whose byte cannot start any pattern.

### Added

- The log records what the scan cost: `scanned 84.3 MB across 3 segment(s) for 9 pattern(s)`.
  That number is what says whether this optimisation was worth doing.
- "Delete Logs" in Developer options, which removes `DynamicBrightness.log` so the next run
  starts clean.

## [0.1.1-rc.6] - 2026-12-22

### Changed

- Defaults are what a fresh install should feel like: brightness 10 in every dimension and
  at night, and file logging **off**. A new install writes no log file until it is asked to.
- The package ships a 128 px icon instead of the 512 px master. The master was 300 KB of a
  540 KB archive, and it is already-compressed pixels that deflate cannot shrink - it
  actually grew by 95 bytes.
- The archive is written with maximum deflate instead of the default level.

### Fixed

- The tick recomputed the ramp and the encoding twenty times a second even with adaptive
  off, when the answer could only change with the settings or the dimension. It now answers
  from what was last applied.

## [0.1.1-rc.5] - 2026-12-22

### Changed

- The signature report describes a range instead of naming one build. A pattern set can
  cover several builds, so `confidence=ambiguous` became `confidence=range` - it never
  meant uncertainty, and it read like an error. The chosen set's label is the range it
  covers.
- A set that was tried first and failed is now named, with how far it got:
  `set 1.26.71 did not resolve (3/4) before using 1.26.70`. On a game newer than the newest
  matching set, that line is the whole diagnosis.
- The library builds with `-fvisibility=hidden`. Only `PLGetModRegistration` and anything
  else marked `PL_EXPORT` is exported, instead of 414 symbols of which 2.8 KB of 45 KB was
  ours. The rest was libc++ leaking into the export table, where another library in the
  same process could interpose it.
- Static library symbols are hidden (`--exclude-libs,ALL`) and unused `NEEDED` entries are
  dropped (`--as-needed`).
- The mod targets compile with `-Wall -Wextra`, which the tests already had.

## [0.1.1-rc.4] - 2026-12-22

### Fixed

- The startup line was logged as an error. It was raised to error level when nothing was
  visible anywhere, which made every healthy run look like a failure. It is info now, and
  it no longer prints the whole supported-build list as though that were the detected build.
- Reopening the menu showed the values from load time. The menu's copy lives in the schema
  we sent it, and the schema was never sent again. It is now re-sent after every accepted
  change and after a reset, throttled to 250 ms with the tick finishing the push.
- Reset applied the **Unknown** brightness to whatever world you were standing in, because
  it re-applied with dimension -1. It now re-applies with the dimension the tick last saw.
- A reset tap arrived twice, once through the legacy button entry and once through the
  schema node, so it reset and saved twice. Repeats within 400 ms are ignored.
- `config.json` was written pretty-printed. The packaged file is minified, but the first
  save replaced it with three times the bytes. It stays minified.
- The keybind control's value was logged as `unknown setting 'keybind'`. It is the
  launcher's to keep; the mod now records it and moves on.
- Disabling could be undone by a tick arriving between `setActive(false)` and the restore,
  which took two separate locks. It is one call under one lock now.
- Four paths could write the on/off state: both module switches, the overlay button and the
  keybind. All four now call the host, which owns the state and tells the menu, so they
  cannot disagree.

## [0.1.1-rc.3] - 2026-12-22

### Fixed

- The modules did not appear in the launcher's mod menu. Comparing against the working
  BedrockTools branch showed the difference: it registers a legacy config entry for every
  setting through `ModuleBuilder::config()`, and only then adds the V2 schema. This mod
  registered the schema alone, so a module carried no entries for the launcher to draw a
  page from. Every setting is now registered both ways.

### Added

- The log file records what the menu did: each module's registration result, and whether
  the preloader accepted the schema. The preloader logs its own rejections under its own
  tag, where nobody would look.

## [0.1.1-rc.2] - 2026-12-22

### Fixed

- The library could not be loaded at all: `dlopen failed: cannot locate symbol
  "_ZN9dynbright4host9isEnabledEv"`. `setEnabled` and `isEnabled` had been deleted from
  `mod.cpp` while the settings key table was introduced, so the menu referenced two
  functions that no longer existed. Both are back.

### Changed

- The shared targets link with `-Wl,--no-undefined`, so a missing definition fails the build
  instead of failing at `dlopen` on a phone. A shared library is allowed to carry undefined
  symbols by default, which is why a green build shipped a library that could not load.

## [0.1.1-rc.1] - 2026-12-22

### Changed

- Version numbering moves to `0.1.1-rc.1`. Semantic versioning compares prerelease
  identifiers lexically, so `0.1.0-rc10` sorts *below* `0.1.0-rc4` - the catalogue picked
  rc4 as the latest release and would never have picked rc13. Bumping the patch puts this
  release above every `0.1.0-*` tag regardless of identifiers, and the dot before the
  number from now on (`-rc.2`, `-rc.10`) keeps the ordering numeric.

### Fixed

- A setting could be added to some paths and not others. `applyKey`, the menu's read path
  and the config file each kept their own list of keys, which is how the logging switches
  ended up readable from the file and invisible in the menu. There is now one table in
  `settings.hpp`, read by all three, and a test that walks it: every key is accepted, every
  key reads back what was written, and an unknown key is refused.

## [0.1.0-rc13] - 2026-12-21

### Fixed

- Adaptive brightness turned daytime pitch black. `effectiveStrength` returned 0 during the
  day as a "not night" signal, which was harmless while 0 was outside the range and became
  a real brightness the moment the floor was lowered. The day value is now the dimension's
  own brightness and the fade runs from it to the night value, which is what the slider
  always implied.
- The logging switches were half-wired: `settingsFlag` had no case for either, so the menu
  showed them off whatever the file said, and `config.cppm` never read or wrote them, so a
  change was lost on restart.
- `patch.cppm` ignored the result of restoring page protection after a write, which leaves a
  code page writable and says nothing. It now reports failure.

### Changed

- 15 is described as **fully lit**, not as vanilla. It never was vanilla: the patched getter
  returns the same maximum the original fullbright stub did, and the game's own per-block
  lighting is only reachable by turning the mod off. The README, the settings page, the
  menu and the homepage now say that.
- README: supported builds corrected to 1.26.40 through 1.26.71, and the status line now
  says what has actually been confirmed on a device rather than that nothing has.

## [0.1.0-rc12] - 2026-12-21

### Changed

- The roadmap is a checklist: verified on a device, built and waiting, before v1.0.0, after
  v1.0.0, and not planned. The old one described intentions in prose and had drifted from
  what the project actually does.
- The site renders those checkboxes as checkboxes.

### Fixed

- Three host tests still asserted the old floor of 2. They now check 0, which is what the
  range allows, and the fade-cost bound accounts for 31 half-steps instead of 27.

## [0.1.0-rc11] - 2026-12-21

### Changed

- Brightness now runs from 0 to 15 instead of 2 to 15. 15 is still exactly what the game
  does on its own; every step below it is dimmer than vanilla, and 0 is pitch black. The
  old floor existed because anything lower used to be pointless, which is no longer true
  when a dimmer is the point. Night Brightness gains the same range, so a fade can travel
  the whole way.
- Every brightness description says what the numbers do, including that below 15 the world
  is darker than vanilla would be.

### Added

- The site has a features grid, a supported-builds table generated from `versions.toml`,
  and a screenshot gallery fed by `showcase/`. Drop images there and the next publish picks
  them up, with the file name as the caption.

## [0.1.0-rc10] - 2026-12-21

### Added

- Logging switches in Developer options: "Log to logcat" and "Log to file", both on by
  default. The file is the only one readable on the phone today; logcat is kept because it
  will work the day the launcher stops filtering its viewer to its own process.
- "Reset Brightness" on the brightness page, which puts every dimension back to 15 without
  touching the adaptive options.
- "Reset All Settings" in Developer options, which restores every default including the
  logging switches.

### Changed

- `tick.hpp` is now `dynbright.tick`, a module with `tick.cpp` as its implementation unit.
  Two headers remain, both deliberately: `include/dynbright/*.hpp` are shared with the host
  tests, which cannot use modules under this build, and `src/host/bridge.hpp` is the seam
  to the optional ui layer.

## [0.1.0-rc9] - 2026-12-21

### Fixed

- Settings showed 15 again every time the menu was reopened. The launcher resolves a
  control's value as runtime value, then `current_value`, then `default_value`, and only
  the last was set. Every node now carries `current_value` too, so the menu shows what the
  mod is actually using.
- Logs were invisible to anyone without a computer. The launcher's log viewer runs
  `logcat --pid <launcher pid>`, and the mod lives in the game's process, so its lines can
  never appear there. Every line is now also written to `DynamicBrightness.log` next to
  `config.json`, rotated at 256 KB.

### Changed

- The Interface category is split three ways: Control (keybind), Developer options
  (diagnostics) and About (what this is, website, catalogue, source, issues, discussions).
- Every brightness slider has its own description, and Custom and Unknown are described in
  user terms rather than ours: Custom is a dimension the mod can identify but not name,
  Unknown is a dimension the mod cannot identify at all. The Unknown text says that if
  every dimension lands there, the mod is not detecting dimensions on that build.
- The keybind is implemented: pressing it toggles the same state the modules and the
  overlay button use.
- The issue form's contact links drop the private-reporting entry, which GitHub adds
  itself when the feature is on, and gain the website and the catalogue page. The README
  and the site footer link Discussions.

## [0.1.0-rc8] - 2026-12-21

### Fixed

- Nothing worked because of one guard. `attach()` refused the target unless the bytes at
  offset 4 were `fmov s0, w0 / ret` - which is the stub this mod writes, not the function
  the game ships. The check could never pass, so the target stayed null and every
  `applyStrength` returned at its first line. The guard now refuses only the case it was
  meant for: bytes that are already our stub, which means a previous load patched and
  never restored.
- The settings module showed no settings. The schema was hand-written JSON, and the
  preloader rejects it: no `"version": 2`, camelCase type names where it wants
  `slider_float`, and no `"key"` on any node. Rejections are logged under the preloader's
  own tag, so from the mod's side it failed silently. The schema is now built with
  `ConfigSchemaBuilder` and `toJson()`, which cannot produce the wrong shape.
- The overlay icons are one sun in two states, lit and grey, instead of two unrelated
  drawings.

### Changed

- The first log line is at error level. A viewer that hides info hides everything the mod
  says, which makes "no logs" look the same as "not loaded".

## [0.1.0-rc7] - 2026-12-21

### Added

- The dimension chips are in the menu. They were a description node and the four toggles
  behind them were unreachable, so half of the adaptive feature could not be tested from a
  launcher at all.
- A line at the very start of loading, naming the mod version and the game builds it
  carries, before anything that can fail.

### Changed

- The `[dynbright]` summary is logged at warning level. A launcher log viewer that hides
  info hides exactly the line needed to diagnose the mod, and one warning line is a cheap
  price for it being visible everywhere.
- The xmake package tree is cached in the build and release workflows. Rebuilding the
  preloader package from source on every run was the slow part of CI, not any script:
  `python3` is preinstalled on the runner and no workflow installs it.

## [0.1.0-rc6] - 2026-12-21

### Added

- One summary line in the log, starting with `[dynbright]`, carrying the detected build, the
  confidence, the source, the signature count and the two addresses a report needs. It is a
  single line to copy instead of five.
- The troubleshooting page explains that the mod logs through Android's own logging, and
  gives the filter to use.

### Changed

- Logging goes through the preloader's logger throughout, which writes with
  `__android_log_print`, so every line lands in logcat under the mod's name. Nothing writes
  to stdout.

## [0.1.0-rc5] - 2026-12-21

### Added

- The mod registers two modules instead of one. "Dynamic Brightness Settings" holds the
  brightness sliders, adaptive options and diagnostics; "Dynamic Brightness Toggle" is the
  on/off switch. The launcher can flip a module without a restart, so the switch now works
  from the overlay without disturbing the settings list.
- An overlay button, bound to the toggle module: one tap turns the brightness change on or
  off. It acts on the module's state rather than on the button's own value, so a tap always
  does something even when the two start out of step.
- Both modules drive the same state and mirror changes into each other, so their switches
  cannot disagree.

### Changed

- The module id changed from `dynbright.brightness` to `dynbright.settings` and
  `dynbright.toggle`. A launcher stores enabled state per module id, so any saved on/off
  state from an earlier build does not carry over; both modules default to enabled.

## [0.1.0-rc4] - 2026-12-21

### Fixed

- The module was missing from the mod menu whenever anything failed to resolve. `load()`
  registered the menu after its early returns, so on a build where the light getter did
  not match, the module never appeared at all - which is precisely when a user needs to
  see why. Registration now happens before anything can fail.
- The menu opened on schema defaults instead of the saved settings, so a `config.json`
  saying 4 displayed as 15. The launcher has no API to push values into a registered
  module, so each node's `defaultValue` now carries the value read from the file at
  registration.
- The module now registers as enabled by default, matching what it does when it loads.

## [0.1.0-rc3] - 2026-12-20

### Fixed

- Offsets are per game build. `Actor::mLevel` and `Actor::mDimension` both moved by 32
  bytes at 1.26.60, and the package carried only the newer numbers, so on 1.26.40 through
  1.26.52 the mod would have read two fields that are not pointers and then dereferenced
  them. That is the one failure in this mod that crashes rather than degrades, and it was
  live on five of the nine supported builds.
- The generated offset table was zeroed for every build, because the generator treated an
  offset as unavailable unless it named the build in a `versions` list it does not have.
  Offsets now always carry their value.

## [0.1.0-rc2] - 2026-12-20

### Added

- The package ships a default `config.json`, so settings can be edited before the first
  launch instead of only after. The defaults are read out of the C++ header when the
  package is built, so the shipped file cannot disagree with what the mod would write.
- The docs are published as a site, built with Vite from `docs/` at build time.
- Actions are on their current releases: checkout v7.0.1, upload-artifact v7.0.2,
  setup-node v7.2.0, setup-xmake v1, setup-ndk v1.6.0, github-script v9.0.0.

## [0.1.0-rc1] - 2026-12-20

First release. Everything below is new, because nothing came before it.

Released as a prerelease, which carries no support commitment: see `SUPPORT.md`.

### Added

- Brightness per dimension: Overworld, Nether, End, Custom and Unknown, each a light level
  from 2 to 15. 15 matches the game's own brightness, 2 is the dimmest value that is not
  darker than vanilla, and anything below 2 leaves the game untouched.
- Unknown is separate from Custom on purpose: one is a dimension this mod does not
  recognise, the other is the game failing to answer at all, which happens on builds where
  the dimension signature is missing.
- Adaptive brightness: follows the in-game clock, fades over 0 to 50 seconds, with a
  separate night brightness and per-dimension chips for where the clock is followed.
- Nine supported game builds, 1.26.40 through 1.26.71, with the patterns read from the
  BedrockTools commits that added support for each. Five distinct pattern sets, because
  Fullbright changed twice, Time changed twice and NormalTick once.
- A signature a build does not have is not required on that build: before 1.26.70 there is
  no `BlockSourceGetDimensionId`, and brightness still applies from the Unknown value.
- Build identification with a reported confidence and source (`exact`, `inferred`,
  `ambiguous`, `partial`) and a deduplicated pattern catalogue, so a build is never
  claimed without saying how sure the mod is.
- Optional mod menu for launchers that provide one, including a diagnostics row showing
  which signatures resolved and how the build was identified.
- A bare `.so` build with no menu dependency, for launchers that load a library directly.
- `config.json`, written on first run, so settings can be edited by hand. Settings are
  clamped on every path and a malformed value is refused rather than written.
- Safety rails: every resolved address is re-read against its pattern before use, the
  light getter's stub is checked before the first write, pointer reads refuse an
  unaligned offset, the dimension id is accepted only in 0..64 and the day tick only in
  0..24000. A wrong address or a missing signature degrades one feature and logs which.
- Host tests for the brightness arithmetic and for every settings path, run in CI.
- `docs/` covering install, settings and troubleshooting for people using the mod.
- Release pipeline: tag, version check against `lip.toml`, both artifacts, notes from this
  changelog.

[Unreleased]: https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/compare/v0.1.1-rc.10...develop
[0.1.1-rc.10]: https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases/tag/v0.1.1-rc.10
[0.1.1-rc.9]: https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases/tag/v0.1.1-rc.9
[0.1.1-rc.8]: https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases/tag/v0.1.1-rc.8
[0.1.1-rc.7]: https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases/tag/v0.1.1-rc.7
[0.1.1-rc.6]: https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases/tag/v0.1.1-rc.6
[0.1.1-rc.5]: https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases/tag/v0.1.1-rc.5
[0.1.1-rc.4]: https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases/tag/v0.1.1-rc.4
[0.1.1-rc.3]: https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases/tag/v0.1.1-rc.3
[0.1.1-rc.2]: https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases/tag/v0.1.1-rc.2
[0.1.1-rc.1]: https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases/tag/v0.1.1-rc.1
[0.1.0-rc13]: https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases/tag/v0.1.0-rc13
[0.1.0-rc12]: https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases/tag/v0.1.0-rc12
[0.1.0-rc11]: https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases/tag/v0.1.0-rc11
[0.1.0-rc10]: https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases/tag/v0.1.0-rc10
[0.1.0-rc9]: https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases/tag/v0.1.0-rc9
[0.1.0-rc8]: https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases/tag/v0.1.0-rc8
[0.1.0-rc7]: https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases/tag/v0.1.0-rc7
[0.1.0-rc6]: https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases/tag/v0.1.0-rc6
[0.1.0-rc5]: https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases/tag/v0.1.0-rc5
[0.1.0-rc4]: https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases/tag/v0.1.0-rc4
[0.1.0-rc3]: https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases/tag/v0.1.0-rc3
[0.1.0-rc2]: https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases/tag/v0.1.0-rc2
[0.1.0-rc1]: https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases/tag/v0.1.0-rc1
