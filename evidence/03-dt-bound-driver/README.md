# Step 3 evidence: a driver bound from the device tree

**Date:** 2026-12-28

**Result:** passed. The kernel matched our driver to the device from our overlay, called `probe`, and the driver took control of GPIO17. Unloading it called `remove` and released the pin.

**Not measured:** the voltage on header pin 11. The pin's state comes from the kernel's own report.

## What was run

On the Pi, step 3 of [docs/development-steps.md](../../docs/development-steps.md), on the code in [02-gpio-demo/](../../02-gpio-demo/). The kernel changed from `6.8.0-1064-raspi` to `6.8.0-1068-raspi` at the reboot in this step, so the module was built twice.

## Files

| File | What it shows |
|---|---|
| [build-1064.txt](build-1064.txt) | First build, before the reboot |
| [device.txt](device.txt), [device-before.txt](device-before.txt), [gpio-before.txt](gpio-before.txt) | After the reboot: the device exists, has no driver, and the pin is unused |
| [stale-insmod.txt](stale-insmod.txt), [stale-dmesg.txt](stale-dmesg.txt) | The new kernel refusing the module built for the old one |
| [build.txt](build.txt) | Second build, for the running kernel |
| [device-loaded.txt](device-loaded.txt), [gpio-loaded.txt](gpio-loaded.txt), [level-loaded.txt](level-loaded.txt) | Driver loaded: device bound, pin owned by the driver, output high |
| [device-after.txt](device-after.txt), [gpio-after.txt](gpio-after.txt) | Driver unloaded: device still there but unbound, pin unused |
| [dmesg.txt](dmesg.txt) | The kernel log for the whole sequence |

## What to notice

| | Before | Loaded | After unloading |
|---|---|---|---|
| `driver` entry on the device | No | Yes | No |
| GPIO17 user | unused | `p4-gpio-demo` | unused |
| GPIO17 direction | input | output | output |

The pin stays an output after the driver releases it. Releasing a pin gives up ownership; it does not restore the earlier direction.
