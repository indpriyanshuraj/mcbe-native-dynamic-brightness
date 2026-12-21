# Settings

Every setting lives under one of three headings: Brightness, Adaptive and Interface.

## Brightness

Brightness is a **light level**, not a multiplier. 15 is the game's own brightness. Lower
values dim the world; they do not darken it below what vanilla would show, because the mod
refuses to go below 2.

| Setting | Range | Default | What it does |
|---|---|---|---|
| Overworld | 2–15 | 15 | Brightness in the Overworld |
| Nether | 2–15 | 15 | Brightness in the Nether |
| The End | 2–15 | 15 | Brightness in the End |
| Custom | 2–15 | 15 | Any dimension this mod does not recognise, such as one added by another mod |
| Unknown | 2–15 | 15 | Used when the game cannot report a dimension at all |

**Why Unknown is separate from Custom.** Custom means "a dimension I do not recognise".
Unknown means "the game did not answer" — which happens on game builds where the mod
cannot read the dimension at all. One is a place; the other is a missing answer. Keeping
them apart means a broken read does not silently apply a setting you chose for a modded
dimension.

Setting 15 writes the game's original code back byte for byte, so at 15 the mod is doing
nothing at all.

## Adaptive

Follows the in-game clock instead of holding one brightness all day.

| Setting | Range | Default | What it does |
|---|---|---|---|
| Adaptive Brightness | on/off | off | Turn the clock-following behaviour on |
| Night Brightness | 3–15 | 15 | How bright it gets at deep night |
| Fade Duration | 0–50 s | 50 s | How long the fade takes. 0 switches instantly |
| Dimensions | chips | on/off/off/on | Where the clock is followed |

Night Brightness starts at 3 because at 2 the fade has no range to travel: it would be a
step, not a fade.

The fade runs inside the dark window, so it finishes before deep night and starts again
before sunrise. It never goes below 2, and it never jumps — a 50 second fade changes the
value about 27 times.

Turning a dimension's chip off means the clock is ignored there and that dimension's
Brightness value applies instead.

## Interface

| Setting | What it does |
|---|---|
| Overlay Button | Adds a button to the in-game overlay, if your launcher has one |
| Game Signatures | Diagnostics. Shows which parts of the game the mod found, and which build it identified |

The Game Signatures row is the first thing to look at if something is wrong. It names each
signature the mod needs and whether it was found.
