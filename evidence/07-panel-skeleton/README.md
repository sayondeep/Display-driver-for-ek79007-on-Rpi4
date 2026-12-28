# Step 7 evidence: panel driver skeleton

**Date:** 2026-12-28

**Result:** passed. Linux lists the panel as display output `DSI-1`, connected, with our 1024 × 600 mode. The screen is black, as intended for this step.

## What was run

On the Pi, step 7 of [docs/development-steps.md](../../docs/development-steps.md), on the code in [04-panel/](../../04-panel/). Kernel `6.8.0-1068-raspi`.

## Files

| File | What it shows |
|---|---|
| [build.txt](build.txt) | The driver build |
| [lsmod.txt](lsmod.txt) | The driver loaded by itself at boot |
| [dmesg.txt](dmesg.txt) | `vc4` bound the DSI output and our `probe` ran |
| [drm.txt](drm.txt) | `card1-DSI-1` is listed next to the HDMI outputs |
| [mode.txt](mode.txt) | `connected`, `1024x600` |
| [modetest-connectors.txt](modetest-connectors.txt) | Full details: 154 × 86 mm, 60.02 Hz, 50 MHz pixel clock |
| [clocks.txt](clocks.txt) | The link clock, the text console's size, and a check for display errors |

## What to notice

- The Pi set its DSI link clock (`plld_dsi1`) to 600 MHz, which is the planned 600 Mbps per lane. The panel's limit is 650.
- The text console is 1024 × 600 and the output is on. The Pi is already sending a picture; the panel ignores it because it is held in reset.
- There are no display errors in the kernel log. The "Fixed dependency cycle" lines are harmless.
