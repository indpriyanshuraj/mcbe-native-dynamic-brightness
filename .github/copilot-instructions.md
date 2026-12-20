# Copilot instructions

## Project

A standalone native mod for Minecraft Bedrock on Android that controls world
brightness. It patches a single game function at runtime. It derives from
BedrockTools but shares no code with it at build time; signatures and offsets are
vendored as data.

## Stack

- C++23 with **C++ modules** (`.cppm`). The only header for our own code is
  `include/dynbright/encoding.hpp`, which is pure constexpr and shared with the tests.
- Third-party headers go in the global module fragment, never as modules.
- xmake, NDK r28c, arm64 only.
- Two build targets: `dynamicbrightness` (no menu, bare `.so`) and
  `dynamicbrightness_mcmod` (adds `src/ui/`, packaged as `.mcmod`).

## Layout

| Path | Holds | May include `pl/`? |
|---|---|---|
| `src/core/` | encoding, patch, config, signatures, controller | **no** |
| `src/host/` | preloader lifecycle, config file IO | yes |
| `src/ui/` | mod menu schema and callbacks | yes, and only here |
| `signatures/`, `offsets/` | data, one file per entry | n/a |
| `tests/` | host-only tests for pure logic | no |

## Conventions

- Comments explain *why*, in one or two lines. The code explains *what*.
- `namespace dynbright::<layer>`; module names are `dynbright.<unit>`.
- Configuration keys are permanent once released. Add, never rename.
- Signatures and offsets come from data files only.
- Threading: atomics or a mutex, named in a comment. One thread writes game code.

## Commands

```sh
python3 scripts/gen_signatures.py --out build/gen     # regenerate the table
xmake f -y -p linux -a x86_64 -m release && xmake build -y tests && ./build/linux/x86_64/release/tests
xmake f -y -p android -a arm64-v8a -m release --ndk=$NDK && xmake -y
python3 scripts/package_mcmod.py --so build/mcmod/libDynamicBrightness.so --out build/package
```

## Do not

- Add a signature or offset as a literal in C++ code.
- Include `pl/` from `src/core/`.
- Write to game memory outside `Controller`, or from any thread but the tick.
- Rename a config key, bump the version, or skip the changelog entry.
- Reveal information the game hides (invisible entities, entities through walls).
