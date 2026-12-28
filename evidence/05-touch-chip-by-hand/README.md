# Step 5 evidence: talk to the touch chip by hand

**Date:** 2026-12-28

**Result:** passed. The touch chip is a Goodix GT911 at address `0x5d` on I2C bus 10.

## What was run

On the Pi, items 2 and 3 of step 5 in [docs/development-steps.md](../../docs/development-steps.md). The bus was enabled with `sudo dtparam i2c_vc=on`. Only the display ribbon was connected; the 5 V, ground and reset wires were not.

## Files

| File | What it shows |
|---|---|
| [buses.txt](buses.txt) | The I2C buses. Bus 10 is the display ribbon's |
| [scan.txt](scan.txt) | One device on bus 10, at `5d` |
| [product-id.txt](product-id.txt) | Four bytes read from register `0x8140`: `0x39 0x31 0x31 0x00`, the text "911" |

## What to notice

The chip can only answer if 3.3 V, ground and both I2C lines are on the right pins. So this also proves that the ribbon is the right way round, which step 4 needs.
