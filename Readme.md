# ESP32-P4 EV board display on a Raspberry Pi

This project brings up the 7-inch touch display from the ESP32-P4-Function-EV-Board on a Raspberry Pi, over the Pi's MIPI DSI connector. It doubles as a hands-on way to learn Linux driver development: device tree overlays, an out-of-tree kernel module, and the display, touch and backlight subsystems.

## Status

The display shows a steady picture from the Pi through our own kernel driver, at 1024 × 600 and 60 Hz, and it comes back by itself after a power cut. The driver is rebuilt automatically when the kernel is updated. Touch works across the whole screen and matches the picture. The backlight can be dimmed from Linux and goes off when the screen blanks. On Ubuntu Desktop, a tap wakes the screen again.

The driver contains one workaround: it changes three bits in the Pi 4's DSI hardware, because the panel rejects the Pi's normal video signal. See entries 22, 25 and 26 of the [learning log](docs/learning-log.md).

| Stage | Steps | State |
|---|---|---|
| Feasibility study (datasheets, schematics, kernel sources) | 0 | Done |
| A. Foundations: build setup, first module, a driver bound from the device tree | 1 to 3 | Done |
| B. Hardware bring-up: wiring and power, touch chip by hand | 4 to 5 | Done, without voltage measurements |
| C. Touch input | 6 | Done |
| D. Display: driver skeleton, first picture, backlight | 7 to 9 | Done |
| E. Finished product: touch and picture together, survives reboots | 10 to 11 | Done |
| F. Optional: Pi 3B+ port, upstream patch | 12 to 13 | Pi 3B+ port dropped; upstream patch not started |
| G. Daily use: steady picture after the screen was off, wake by tap | 14 | Done |

A step counts as done only when its result has been shown working and its evidence is saved in `evidence/`.

## Hardware

| Part | Details |
|---|---|
| Display | 7-inch, 1024 × 600, panel AML070JGI50-07403L, driver chip EK79007AD (with EK73217) |
| Display adapter | "ESP32-P4-HMI-SubBoard" v1.2, the LCD adapter board from the P4 kit |
| Touch | Capacitive, Goodix GT911, I2C address `0x5d` |
| Host | Raspberry Pi 4 Model B rev 1.2 (4 GB), Ubuntu 24.04.5 LTS: Server with kernel 6.8.0-1068-raspi (steps 1 to 11), Desktop with 6.8.0-1064-raspi and 6.8.0-1068-raspi (step 14) |

A Raspberry Pi 3B+ was the original target. That port was dropped; the Pi 4 is the only board this has been tested on.

## Repository layout

All code for the project lives here. It is edited on the Mac, copied to the Pi and built there.

Code folders are numbered in the order they are developed. Each holds its source, its `Makefile`, and its device tree overlay source where it has one.

| Folder | Contents | State |
|---|---|---|
| [01-hello/](01-hello/) | First kernel module, a toolchain check | Built and loaded on the Pi |
| [02-gpio-demo/](02-gpio-demo/) | Small driver bound from the device tree, and its overlay | Built, loaded and bound on the Pi |
| [03-touch/](03-touch/) | Touch overlay | Installed and working on the Pi |
| [04-panel/](04-panel/) | Panel driver module for the EK79007, and its overlay | Installed and working on the Pi |
| `05-touch-paint/` | Finger-paint test program | Working on the Pi |
| [06-touch-wake/](06-touch-wake/) | Background program that wakes the desktop when the display is tapped | Installed and working on the Pi |
| `evidence/` | Saved command output and photos, one folder per finished step, numbered by step | Added as steps finish |
| [docs/](docs/) | Plan, development steps and learning log | Present |

## Documents

- [docs/using-the-display.md](docs/using-the-display.md): what another project needs to know to show something on this display.
- [docs/plan.md](docs/plan.md): the step-by-step plan, with what each step teaches, what it shows and what evidence it leaves.
- [docs/development-steps.md](docs/development-steps.md): every step with the commands to run, in order.
- [docs/learning-log.md](docs/learning-log.md): what was learned and decided, with dates and sources.

## References

- [EK79007AD datasheet](https://dl.espressif.com/dl/schematics/display_driver_chip_EK79007AD_datasheet.pdf)
- [Panel datasheet](https://dl.espressif.com/dl/schematics/display_datasheet.pdf)
- [LCD adapter board schematic](https://dl.espressif.com/dl/schematics/esp32-p4-function-ev-board-lcd-subboard-schematics.pdf)
- [ESP32-P4-Function-EV-Board user guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32p4/esp32-p4-function-ev-board/user_guide.html)
- [Raspberry Pi 4 reduced schematic](https://datasheets.raspberrypi.com/rpi4/raspberry-pi-4-reduced-schematics.pdf)
- [Espressif's EK79007 driver for ESP-IDF](https://github.com/espressif/esp-iot-solution/blob/master/components/display/lcd/esp_lcd_ek79007/esp_lcd_ek79007.c)
- [Mainline Linux driver for an EK79007-based panel (4-lane)](https://github.com/torvalds/linux/blob/master/drivers/gpu/drm/panel/panel-lxd-m9189a.c)
- [Ubuntu 24.04 Raspberry Pi kernel tree](https://git.launchpad.net/~ubuntu-kernel/ubuntu/+source/linux-raspi/+git/noble)
