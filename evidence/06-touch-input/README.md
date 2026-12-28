# Step 6 evidence: touch input

**Date:** 2026-12-28

**Result:** passed. Linux reports touches on the display as input events, using Ubuntu's own `goodix_ts` driver and our overlay.

## What was run

On the Pi, step 6 of [docs/development-steps.md](../../docs/development-steps.md), with the overlay in [03-touch/](../../03-touch/). Kernel `6.8.0-1068-raspi`.

## Files

| File | What it shows |
|---|---|
| [lsmod.txt](lsmod.txt) | The driver loaded by itself |
| [dmesg.txt](dmesg.txt) | The driver found the chip: ID 911, version 1060 |
| [evtest.txt](evtest.txt) | First test: one tap in each corner |
| [corners.txt](corners.txt) | Second test: top left, then top right |

## Corner coordinates

The reported range is X 0 to 1023 and Y 0 to 599. From the second test, as the display was held:

| Corner | Measured (X, Y) | If the touch matched the way it was held |
|---|---|---|
| Top left | (1019, 577) | (0, 0) |
| Top right | (12, 588) | (1023, 0) |

Both axes are reversed, so the touch is turned by 180° compared with the way the display was held.

The first test reached all four corners, but the tap order noted for it does not fit any single orientation. Only the second test is used for orientation.
