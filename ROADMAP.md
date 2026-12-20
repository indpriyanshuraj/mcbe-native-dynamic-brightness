# Roadmap

What is in, what is next, and what is deliberately out. Versions are intentions, not
promises; anything here can move if a device run says something more urgent.

## 0.1.0 — the first release candidate

- Brightness per dimension, adaptive day/night with a configurable fade, dimension chips.
- Nine supported game builds (1.26.40 through 1.26.71) with real per-version patterns,
  read from the BedrockTools commits that added them.
- Build identification with a reported confidence and source, a deduplicated pattern
  catalogue, and address verification before anything is written.
- Two artifacts: a bare `.so` with no menu, and an `.mcmod` with one.
- Host tests for the arithmetic and every settings path.

## 0.1.1 — what a device run turns up

- Whatever the first real test reports. Nothing else goes in until that exists.
- Known gaps to close here: the menu opens on schema defaults instead of the saved
  values, and there is no overlay button or keybind yet.

## 0.2.0 — usable by someone who did not build it

- A docs site, one page per setting, generated from the same schema the mod ships so the
  two cannot drift.
- Manual version override in `config.json` for debugging, falling back to automatic
  identification when the named build does not resolve.
- Overlay button and keybind.
- Issue and project automation: every issue and pull request lands on the board with its
  area and priority already set.

## 1.0.0 — supported

- Config schema frozen: keys are added, never renamed.
- Stable releases get fixes; prereleases do not.
- An upgrade path tested from the previous stable.

## Deliberately out of scope

- Anything that reveals what the game hides: invisible entities, entities through walls,
  other players' data the game does not show.
- Telemetry, analytics, or any network call the user did not ask for.
- Bundling game assets.
- Supporting builds older than the ones BedrockTools has a verified signature set for.
  Guessing patterns is how mods start crashing on someone else's phone.
