# Step 4 evidence: wiring and power

**Date:** 2026-12-28

**Result:** passed, without a multimeter. The backlight is on, and the Pi boots normally with the display connected.

## Wiring

| Adapter | Pi |
|---|---|
| J3, by the P4 kit's LCD ribbon | DISPLAY connector |
| J6 pin 2, GND | Header pin 6 |
| J6 pin 6, RESET_LCD | Header pin 11 (GPIO17) |
| J6 pin 1, 5V | Header pin 2 |

## How it was checked

| Check | Result |
|---|---|
| Ribbon orientation | The touch chip answers over the ribbon: [step 5 evidence](../05-touch-chip-by-hand/) |
| Backlight | On, reported by the user |
| Pi with the display attached | [boot-check.txt](boot-check.txt): normal boot, no low-voltage flags (`throttled=0x0`), touch chip still answers |
| Panel supply rails | Not measured. The same display, adapter and ribbon showed a picture on the P4 board |
| Reset wire | Not proven. Step 8 is the first real test |
