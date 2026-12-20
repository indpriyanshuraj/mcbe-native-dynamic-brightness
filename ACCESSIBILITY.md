# Accessibility

This mod changes how bright the world looks, which makes it an accessibility
feature as much as a visual one. The commitments below describe what the mod
aims to guarantee and where it currently falls short.

## What this mod does for accessibility

- **Brightness is adjustable, not binary.** The slider runs from vanilla to full
  brightness instead of being a single on/off switch, so people who need a
  moderate lift rather than a washed-out screen have somewhere to land.
- **Adaptive brightness reduces sudden change.** Rather than snapping to full
  brightness at sunset, the fade can be spread over up to 50 seconds, and set to
  zero by anyone who prefers an instant switch.
- **Settings are per dimension.** A player who wants vanilla lighting in the
  Nether and a lift in the Overworld can have both, without editing files.
- **No flashing.** Nothing in this mod strobes, blinks or animates faster than
  the fade you configure.

## Known gaps

- The mod menu is provided by the launcher, not by this project. Font scaling
  and screen-reader behaviour in that menu are outside our control; report those
  to [LiteLDev/preloader-android](https://github.com/LiteLDev/preloader-android).
- The overlay button is icon-only. Its icon changes with state, but there is no
  text label, so it is not usable with a screen reader.
- Colour choices in the overlay icon are fixed and not user-adjustable.

## Reporting an accessibility barrier

Open a feature request through the issue forms and mention accessibility. If a
barrier makes the mod unusable for you, say so plainly; those reports are
prioritised over cosmetic requests.

Please include the game version, the launcher version and what you were using to
interact with the device (touch, external keyboard, screen reader, switch
access).
