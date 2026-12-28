# Step 14 evidence: screen off and on without shaking, wake by tap

**Date:** 2026-12-29

**System:** Raspberry Pi 4, Ubuntu Desktop 24.04.5, kernel 6.8.0-1064-raspi, driver installed through DKMS

**Result:** passed. The picture no longer shakes after the screen has been off, and one tap wakes the desktop with no keyboard or mouse connected.

## Files

| File | What it shows |
|---|---|
| [rounds.txt](rounds.txt) | Six rounds in random order, judged without knowing the order: shaking in all three rounds without the fix, in none of the three with it |
| [other-runs.txt](other-runs.txt) | The single runs before that, including one that does not fit |
| [cycles.txt](cycles.txt) | 20 fast off/on cycles without an error |
| [tap-to-wake.txt](tap-to-wake.txt) | The log of a real screen blank and a tap |

Shaking was judged by eye. There is no recording of it.

## Not covered

- Dark for longer than about a minute.
- The voltage across the glass was not measured. The cause is worked out from the schematic, the datasheet and these tests.
- The panel's own pictures were not looked at with the backlight on. That it draws them is concluded from the effect.
