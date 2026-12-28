# Step 11 evidence: survives reboots and updates

**Date:** 2026-12-29

**Result:** passed. After two cold starts in a row the login screen appeared by itself, and the driver is rebuilt automatically for another kernel.

## Files

| File | What it shows |
|---|---|
| [config.txt](config.txt) | The lines in `/boot/firmware/config.txt` the display needs |
| [dkms.txt](dkms.txt) | Ubuntu's kernel-install script building the driver for a second kernel |
| [cold-boot-1.txt](cold-boot-1.txt), [cold-boot-2.txt](cold-boot-2.txt) | State after each cold start: display, drivers, backlight, kernel log |
| [kernel-update.txt](kernel-update.txt) | A real kernel update, done later the same day on Ubuntu Desktop |

## How the cold starts were done

Clean shutdown, power unplugged for about ten seconds, power back on. Nothing was typed on the Pi before the login screen appeared. The picture was seen by eye.

## Not covered

- Touch was not tried by hand after the cold starts. Its driver loaded and found the chip both times; step 10 shows it working.
