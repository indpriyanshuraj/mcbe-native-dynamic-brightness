# Settings

Every setting lives under one of three headings: Brightness, Adaptive and Interface.

## Brightness

Brightness is a **light level**, not a multiplier, and it runs from **0 to 15**.

| Value | What you see |
|---|---|
| 15 | Exactly what the game does on its own |
| 12, 10, 8 … | Dimmer than vanilla. Each step down is a visible change |
| 0 | Pitch black |

Lowering a value below 15 makes the world darker than vanilla would be, which is the point
of a dimmer. Nothing is clamped away: the whole range applies.

| Setting | Range | Default | What it does |
|---|---|---|---|
| Overworld | 0–15 | 15 | Brightness in the Overworld |
| Nether | 0–15 | 15 | Brightness in the Nether |
| The End | 0–15 | 15 | Brightness in the End |
| Custom | 0–15 | 15 | Dimensions the mod can identify but not name, such as one added by another mod |
| Unknown | 0–15 | 15 | Used when the mod cannot tell which dimension you are in at all |

**Why Unknown is separate from Custom.** Custom means "a dimension I do not recognise".
Unknown means "the game did not answer" — which happens on game builds where the mod
cannot read the dimension at all. One is a place; the other is a missing answer. Keeping
them apart means a broken read does not silently apply a setting you chose for a modded
dimension.

At 15 the mod writes the game's original code back byte for byte, so at 15 it is doing
nothing at all. If every dimension ends up on Unknown, the mod is not detecting dimensions
on your game build — the log says which signature is missing.

## Adaptive

Follows the in-game clock instead of holding one brightness all day.

| Setting | Range | Default | What it does |
|---|---|---|---|
| Adaptive Brightness | on/off | off | Turn the clock-following behaviour on |
| Night Brightness | 0–15 | 15 | How bright it gets at deep night |
| Fade Duration | 0–50 s | 50 s | How long the fade takes. 0 switches instantly |
| Dimensions | chips | on/off/off/on | Where the clock is followed |

The fade travels between the dimension's own brightness and Night Brightness, so a night
value below the day value is what makes a fade visible.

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
