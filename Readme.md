# ESP32-P4 EV board display on a Raspberry Pi

This project brings up the 7-inch touch display from the ESP32-P4-Function-EV-Board on a Raspberry Pi, over the Pi's MIPI DSI connector. It doubles as a hands-on way to learn Linux driver development: device tree overlays, an out-of-tree kernel module, and the display, touch and backlight subsystems.

## Status

Planning and board setup. No driver code exists yet, and nothing has been tested with the display connected.

| Step | State |
|---|---|
| Feasibility study (datasheets, schematics, kernel sources) | Done |
| Pi booted and reachable over SSH | Done |
| Build tools installed on the Pi | In progress |
| Wiring, touch, backlight, panel driver | Not started |

## Hardware

| Part | Details |
|---|---|
| Display | 7-inch, 1024 × 600, panel AML070JGI50-07403L, driver chip EK79007AD (with EK73217) |
| Display adapter | "ESP32-P4-HMI-SubBoard" v1.2, the LCD adapter board from the P4 kit |
| Touch | Capacitive, I2C. Believed to be a Goodix GT911; not yet confirmed |
| Host | Raspberry Pi 4 Model B (8 GB), Ubuntu Server 24.04.5 LTS, kernel 6.8.0-1064-raspi |

A Raspberry Pi 3B+ was the original target. The same driver should work there with different timing numbers; see the last step in the development steps.

## Repository layout

All code for the project lives here. It is edited on the Mac, copied to the Pi and built there.

| Folder | Contents | State |
|---|---|---|
| [hello/](hello/) | First kernel module, a toolchain check | Present, not yet built |
| `overlays/` | Device tree overlay sources for touch, panel and backlight | Added in steps 5 to 7 |
| `driver/` | Panel driver module for the EK79007 | Added in step 6 |
| [docs/](docs/) | Development steps and learning log | Present |

## Documents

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
