# Step 8 evidence: first picture

**Date:** 2026-12-28

**Result:** passed. The display shows steady colour bars from the Pi, also after a normal reboot. Seen by eye; no photo was taken.

## Final settings

| Setting | Value |
|---|---|
| Link | 2 lanes, 600 Mbps each, 24 bits per pixel |
| Pixel clock and refresh | 50 MHz, 60 Hz |
| Across (picture, front porch, sync, back porch) | 1024, 128, 10, 150 |
| Down (same order) | 600, 12, 1, 22 |
| Driver flags | video, commands at low speed, clock may rest |
| Pi register `DISP0_CTRL` | `0x0001939d`: bits 7, 8 and 9 set, so that every gap is filled |

Kernel `6.8.0-1068-raspi`, on the code in [04-panel/](../../04-panel/).

## Files that show the result

| File | What it shows |
|---|---|
| [dmesg.txt](dmesg.txt) | A normal boot: panel on, video on, no errors |
| [clocks.txt](clocks.txt) | The link clock at 600 MHz |
| [registers.txt](registers.txt) | The Pi's DSI registers while the bars were showing |
| [modetest-connectors.txt](modetest-connectors.txt) | `DSI-1`, connected, with our mode |
| [first-picture-clean-start.txt](first-picture-clean-start.txt) | The first picture, and which filler bits were needed |
| [reliable-start.txt](reliable-start.txt) | 5 of 5 reboots and 40 of 40 off and on cycles accepted |
| [root-cause-search.txt](root-cause-search.txt) | What we ruled out while looking for the reason |

## Files from the search

These are kept as a record of the fault-finding.

| File | What it shows |
|---|---|
| `dmesg-black-screen.txt`, `dmesg-highspeed-test.txt`, `dmesg-readback.txt` | Early attempts on the Pi with a black screen |
| `stream-settings-test.txt`, `second-pi-stream-test.txt` | Early tests of the Pi's video settings |
| `p4-*.txt` | The same panel on the ESP32-P4, with many settings |

**Do not use the `p4-*` tables to judge settings.** They count an error report as a failure, but the P4 showed a good picture after such a report. Some of those tests also read from the panel while video was running, which by itself can spoil the picture.
