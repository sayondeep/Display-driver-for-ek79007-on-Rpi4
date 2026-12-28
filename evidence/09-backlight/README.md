# Step 9 evidence: backlight control

**Date:** 2026-12-29

**Result:** passed. The brightness can be set from Linux, and the backlight goes off when the screen blanks.

## What was seen by eye (no photos)

| Setting | Seen |
|---|---|
| Brightness 255 (full) | Text login screen at normal brightness |
| Brightness 20 | Clearly dimmer, still readable |
| Screen blanked | Completely dark |

## Files

| File | What it shows |
|---|---|
| [backlight.txt](backlight.txt) | Power state, brightness and PWM signal at boot, at three levels, blanked and unblanked |

## What to notice

- `duty` is how long the pin is on in each cycle of 200000 ns. It follows the brightness number: 20 of 255 gives 15686 ns, which is 7.8%.
- `power=0` means on and `power=4` means off. Blanking sets the duty to 0 but keeps the brightness number, so unblanking brings back the same level.
- After 15 more off and on cycles the backlight was still right, and the kernel log had no errors from the panel driver.

Kernel `6.8.0-1068-raspi`, on the code in [04-panel/](../../04-panel/). The wire goes from J6 pin 5 (`PWM`) to GPIO18, header pin 12.
