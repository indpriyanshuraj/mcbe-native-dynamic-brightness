# Roadmap

A checklist rather than a set of promises. Ticked means done and in a published build;
unticked means not done, with the reason in the line.

## Verified on a device

- [x] The patch applies and brightness changes with the slider
- [x] The toggle module turns the change on and off
- [x] The overlay button switches it, and its icon reflects the state
- [x] The settings module appears in the mod menu

## Built, waiting on a device run

- [x] Adaptive brightness: fades over 0 to 50 seconds at sunset and before sunrise
- [x] Per-dimension values, including a separate Custom and Unknown
- [x] Brightness from 0 to 15, with 15 matching vanilla exactly
- [x] Nine game builds, 1.26.40 through 1.26.71, with per-build patterns and offsets
- [x] `config.json` shipped in the package and kept in step with the menu
- [x] A log file beside the config, plus switches for the file and for logcat
- [x] Reset for brightness alone, and for every setting
- [x] Keybind that toggles the same state as the module and the button
- [ ] Adaptive fade seen working on a phone
- [ ] Per-dimension switching confirmed by walking through a portal
- [ ] The tick hook seen reading the local player's dimension, not another actor's, with
      entities and players spread across dimensions
- [ ] Keybind and both reset buttons tried on a phone

## Before v1.0.0

- [ ] Screenshots in `showcase/`, so the site shows the mod rather than describing it
- [ ] A catalogue pull request to `liteldev.github.io` adding this repository
- [ ] Area, Priority and Target fields on the project board
- [ ] One build with every feature exercised in the same session
- [ ] The first non-prerelease, once the three device checks above pass

## After v1.0.0

- [ ] Profiles, so a setup can follow a world or a server
- [ ] A choice of fade curve
- [ ] Naming custom dimensions instead of calling them Custom

## Not planned

- [ ] Anything invisible or out-of-blocks. These are cheat-adjacent, and a mod that ships
      them stops being installable by people who want a dimmer.
- [ ] A second copy of the settings in another format. One file, one truth.
