# Step 10 evidence: touch and picture together

**Date:** 2026-12-29

**Result:** passed. A line drawn with a finger appears under the finger, over the whole screen including the corners.

**Needed for this:** `touchscreen-inverted-x` and `touchscreen-inverted-y` in the touch overlay, because the touch was turned by 180° compared with the picture.

## Files

| File | What it shows |
|---|---|
| [build.txt](build.txt) | The program builds without warnings |
| [before-fix.txt](before-fix.txt) | A finger on the red box at the top left was reported at the bottom right |
| [after-fix.txt](after-fix.txt) | After the fix, the first touch on the red box was reported at (35, 5) |
| [drawing-handwriting.png](drawing-handwriting.png) | Handwriting on the screen, the right way round |
| [corners.txt](corners.txt) | Touches in the four corners, within about 5 pixels of the edges |
| [drawing-corners.png](drawing-corners.png) | The marks those touches left |

The two pictures are copies of the screen's memory, not photos. That the line is under the finger was seen by eye.

Kernel `6.8.0-1068-raspi`, on the code in [05-touch-paint/](../../05-touch-paint/) and [03-touch/](../../03-touch/).
