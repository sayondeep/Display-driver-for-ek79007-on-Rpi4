# Learning log

A dated record of what was learned and decided, newest entries at the bottom. Each entry says how the fact was established, so a later reader can tell a measurement from an assumption.

| Label | Meaning |
|---|---|
| **Measured** | Read from the real board or instrument |
| **From source** | Read in a datasheet, schematic or kernel source file |
| **Assumed** | Believed true, not yet checked |

To add an entry, copy this template:

```
## Entry N: <one-line finding> (YYYY-MM-DD)

**What we learned:** ...
**How we know:** Measured / From source / Assumed, with the file, command or link.
**What it changes:** ...
```

---

## Terms used in this project

| Term | Meaning |
|---|---|
| MIPI DSI | The serial display link between the Pi and the panel. It carries both pixel data and commands |
| Lane | One differential pair of DSI data wires. More lanes means more bandwidth |
| DCS command | A standard or vendor command sent to the panel over DSI, for example "sleep out" |
| Panel driver | A small kernel driver that powers a panel up, sends its start-up commands and reports its video timing |
| DSI host driver | The driver for the Pi's DSI transmitter (`vc4_dsi`). It already exists; the panel driver plugs into it |
| DRM / KMS | The kernel's display framework. The panel driver and DSI host driver are both parts of it |
| Device tree | A data file that tells the kernel which hardware is present and how it is wired |
| Overlay | A device tree fragment added at boot through `config.txt`, used to describe add-on hardware |
| Out-of-tree module | A kernel module built outside the kernel source tree, against the installed kernel headers |
| Probe | The function the kernel calls when it matches a driver to a device |

---

## Entry 1: The display is electrically compatible with the Pi (2026-12-28)

**What we learned:**

- The adapter board's connector J3, the P4 main board's DSI connector and the Pi's DISPLAY connector all have the same 15-pin pinout: ground, data lane 1, ground, clock, ground, data lane 0, ground, I2C clock, I2C data, ground, 3.3 V, 3.3 V.
- The adapter routes only 2 of the panel's 4 data lanes. The Pi connector also carries 2.
- The ribbon's 3.3 V powers only the touch chip and pull-ups. The panel's supply rails and the backlight come from a separate 5 V input (USB-C or J6 pin 1).
- RESET_LCD is pulled low on the adapter by 10 kΩ. The host must drive it high or the panel never leaves reset.
- LED_CTRL is pulled high, so the backlight is on whenever 5 V is present.

**How we know:** From source. Adapter schematic (ESP32-P4-HMI-SubBoard v1.2), P4 main board schematic v1.52, Raspberry Pi 3B+ and 4 reduced schematics.

**What it changes:** No level shifters or adapter boards are needed. Wiring is the kit's ribbon plus a few jumper wires.

---

## Entry 2: The panel needs start-up commands, so the generic overlay is not enough (2026-12-28)

**What we learned:**

- The EK79007 powers up in 4-lane mode. 2-lane mode is selected by setting the `En_2lane` bit: write `0x10` to register `B2h`.
- Espressif's ESP-IDF driver sends that write, then gamma registers `80h` to `86h`, then sleep-out, a 120 ms wait and display-on.
- The Pi's `vc4-kms-dsi-generic` overlay sets video timing only and sends no commands.
- Mainline Linux has a driver for another EK79007-based panel (`panel-lxd-m9189a.c`). It is fixed at 4 lanes.

**How we know:** From source. EK79007AD datasheet rev 1.9 (register RB2h, page 27); `esp_lcd_ek79007.c`; the generic overlay source; the mainline driver source.

**What it changes:** A custom panel driver is required. The mainline driver is the template.

---

## Entry 3: Link speed is constrained from both sides (2026-12-28)

**What we learned:**

- Required speed per lane = pixel clock × 24 bits ÷ number of lanes. With 2 lanes that is pixel clock × 12.
- The panel's limit in 2-lane mode is 650 Mbps per lane.
- The Pi's DSI host can only produce whole-number divisions of its clock source, and it rounds **up** to the next available speed.
- On the Pi 4 the clock source runs at 3 GHz, giving 750, 600 and 500 Mbps as the nearby options.
- The usual timing for this panel (1354 × 636 total at 60 Hz, 51.7 MHz) needs 620 Mbps, which would round up to 750 Mbps and exceed the panel's limit.
- The panel accepts, at 60 Hz, a pixel clock from 40.8 to 51.2 MHz, a line length of 1114 to 1344 pixels and a frame height of 610 to 635 lines.

**How we know:**

- Measured: the 3 GHz clock, read on the Pi 4 from `/sys/kernel/debug/clk/clk_summary` (`plld`).
- From source: the rounding rule, in `vc4_dsi.c` (`vc4_dsi_bridge_mode_fixup`); the panel limits, in the datasheet (features list and the 2-lane input timing table, page 37).
- Assumed: that the Pi 3B+ clock source runs at 2 GHz.

**What it changes:** The driver's video mode must have a pixel clock of at most 50 MHz, so the link lands on 600 Mbps. The exact porch values are chosen during bring-up.

---

## Entry 4: The kernel version decides which driver API is available (2026-12-28)

**What we learned:**

- Ubuntu 24.04's Pi kernel is based on Linux 6.8. It does not have the newer DSI helper functions (`mipi_dsi_dcs_write_seq_multi` and related) or `devm_drm_panel_alloc`, both of which the mainline driver uses.
- The older equivalents are present: `mipi_dsi_dcs_write_seq`, `mipi_dsi_generic_write`, `drm_panel_init`.
- The Pi's DSI host driver in this kernel has the same clock-rounding logic and supports sending commands in low-power mode.

**How we know:** From source. `include/drm/drm_mipi_dsi.h`, `include/drm/drm_panel.h` and `vc4_dsi.c` in the Ubuntu noble `linux-raspi` tree.

**What it changes:** The driver is written in the 6.8 style. A later upstream submission needs a small port to the current API.

---

## Entry 5: Touch needs no new driver (2026-12-28)

**What we learned:**

- The kernel ships a Goodix touch driver (`goodix_ts`), and it is present as a module on the board.
- With no interrupt line described, that driver polls the chip about 60 times a second, so the INT_TP wire is optional.
- The stock `goodix` overlay targets I2C bus 1 at address `0x14`. The display's touch chip is on the display I2C bus, which appears as bus 10 once `dtparam=i2c_vc=on` is set. *(Corrected in entry 15: this first said `i2c_csi_dsi`.)*

**How we know:**

- From source: `goodix.c` and `goodix-overlay.dts` in the 6.8 tree.
- Measured: `modinfo goodix_ts` on the board; the `i2c_csi_dsi` parameter in the board's overlay README; the `i2c10` alias in the board's device tree.
- Assumed: that the touch chip is a GT911. The P4 user guide does not name it. *(Confirmed in entry 15.)*

**What it changes:** Touch needs only a project-specific overlay. Step 5 of the development steps confirms the chip and address first.

---

## Entry 6: Board and operating system decisions (2026-12-28)

**What we learned:**

- The first plan was a Pi 3B+ with Raspberry Pi OS Lite (64-bit) on an SD card.
- The board that was actually booted is a Pi 4 Model B (8 GB) with Ubuntu Server 24.04.5 LTS on a USB drive, kernel 6.8.0-1064-raspi. It was thought to be running the Desktop edition; it is Server.
- Ubuntu lists the 3B+ as Server-supported only, on 22.04, 24.04 and 26.04.

**How we know:** Measured: `/proc/device-tree/model`, `/etc/os-release`, `uname -r` and the installed package list on the board. From source: Ubuntu's Raspberry Pi support matrix.

**What it changes:** The Pi 4 is the project board. It has the same display connector and more memory, and Ubuntu 24.04 matches the other projects it is used for. The 3B+ becomes an optional port at the end.

**Lesson:** read the board's identity from the board before planning around it.

---

## Entry 7: The two ribbon cable types are not interchangeable (2026-12-28)

**What we learned:**

- The P4 kit has two 15-pin ribbons. The "reverse direction" one (contacts on opposite faces at the two ends) is for the display; the "forward" one is for the camera.
- Between two identical connectors, the wrong type mirrors the pin order. Pin 1 (ground) would meet pin 15 (3.3 V).

**How we know:** From source: the P4 user guide states which cable is for which port. Assumed: the mirroring consequence is reasoned from the connector geometry, not tested.

**What it changes:** Step 4 of the development steps has a multimeter check to do before the first power-up.

---

## Entry 8: Step 1 done; a module is tied to one exact kernel build (2026-12-28)

**What we learned:**

- A module is built against the headers of one specific kernel. The headers package installs the kernel's build system at `/usr/src/linux-headers-<version>`, and `/lib/modules/<version>/build` is a link to it. Every module build in this project points at that link.
- The kernel reports the compiler it was built with in `/proc/version`. Here it is GCC 13.3.0, the same version the Pi now has, which is what a module build wants.
- `linux-headers-raspi` is a "follow the latest" package. It installed headers for `6.8.0-1068`, while the Pi is running `6.8.0-1064`. So a newer kernel is available, and Ubuntu may install it on its own through automatic security updates. *(Corrected in entry 11: our own install command had already installed it.)*

**How we know:** Measured. [evidence/01-build-setup/](../evidence/01-build-setup/): `setup.txt` and `tools.txt`.

**What it changes:**

- Always build with `$(uname -r)` in the path, never a typed version number, so the build follows whichever kernel is running.
- If `uname -r` changes after a reboot, rebuild every module before debugging anything else. Step 11 makes that automatic.

---

## Entry 9: How the hello module and its Makefile work (2026-12-28)

Notes from walking through [01-hello/hello.c](../01-hello/hello.c) and [01-hello/Makefile](../01-hello/Makefile) before running step 2.

**What we learned:**

The source file, piece by piece:

| Piece | What it does |
|---|---|
| `#include <linux/init.h>`, `<linux/module.h>` | Kernel headers, not C library ones. A module cannot use `stdio.h` or `printf` |
| `hello_init` | Called once by the kernel at load time. Returning `0` means "loaded"; a negative error code makes the load fail |
| `hello_exit` | Called once at unload time. A real driver undoes here whatever its init did |
| `pr_info` | The kernel's `printf`. It writes to the kernel log, read with `dmesg` |
| `static` | Keeps the function names private to the file, so they cannot clash with other kernel names |
| `__init`, `__exit` | Mark code needed only at start-up or only at removal, so the kernel can free or drop it |
| `module_init`, `module_exit` | Tell the kernel which functions are the entry and exit points. The kernel does not know our function names otherwise |
| `MODULE_LICENSE("GPL")` | Stored in the module and shown by `modinfo`. Without a GPL-compatible licence the kernel is marked tainted and GPL-only functions are refused |

The Makefile is read twice, by two different programs:

| Line | Read by | What it does |
|---|---|---|
| `obj-m += hello.o` | The kernel's build system | "Build `hello.o` as a loadable module." It works out that `hello.o` comes from `hello.c` |
| `KDIR ?= /lib/modules/$(shell uname -r)/build` | Our `make` | Where the kernel's build system lives: the headers folder for the running kernel |
| `all:` and `clean:` | Our `make` | What runs for `make` and `make clean` |

The line under `all:` hands the work to the kernel's build system:

```
$(MAKE) -C $(KDIR) M=$(CURDIR) modules
```

| Part | Question it answers |
|---|---|
| `-C $(KDIR)` | Whose Makefile to run: the kernel's |
| `M=$(CURDIR)` | Where the module source is: this folder |
| `modules` | What job to do |
| `obj-m` line | Which files in that folder become modules |

`modules` is a make target, a named job defined in the kernel's top-level Makefile. It is not a language keyword. The same line with a different last word does a different job: `clean` deletes the build output, and `modules_install` copies the `.ko` into `/lib/modules/<version>/` so the kernel can find it at boot.

Asking for `modules` runs three stages:

1. Compile `hello.c` into `hello.o`.
2. Generate and compile `hello.mod.c`, a small file holding the metadata and the kernel version stamp.
3. Link both into `hello.ko`, the loadable module.

What happens on load and unload:

| Command | What the kernel does |
|---|---|
| `sudo insmod hello.ko` | Checks the version stamp and the signature, copies the code into kernel memory, connects the module's calls to the kernel's own functions, then calls `hello_init` |
| `sudo rmmod hello` | Calls `hello_exit`, then frees the module's memory |

**How we know:** From source: the two files in `01-hello/` and how the kernel's build system treats them. Measured: the three build stages appear as `CC`, `MODPOST` and `LD` in [evidence/02-first-module/build.txt](../evidence/02-first-module/build.txt).

**What it changes:** Every driver in this project has this same outline. The difference is that a driver's init registers the driver with a subsystem, where this one only prints. The Makefile for each later module is this one with a different name on the `obj-m` line.

---

## Entry 10: Step 2 done; what the kernel says when it loads our module (2026-12-28)

**What we learned:**

- The build has three stages, visible in the output: `CC` compiles `hello.c`, `MODPOST` generates the metadata file, `LD` links `hello.ko`.
- `vermagic` is the kernel version stamp inside the module. Ours reads `6.8.0-1064-raspi SMP preempt mod_unload modversions aarch64`. *(Entry 12 explains which part of it the kernel really checks.)*
- Loading any module built outside the kernel tree marks the kernel as "tainted" and logs it once: `hello: loading out-of-tree module taints kernel`. Taint is a flag for people reading bug reports; it does not change how the kernel runs.
- The predicted "module verification failed" warning did not appear. The prediction was wrong about this board: the kernel prints that message once per boot, and an unsigned module shipped by Ubuntu (`vc_sm_cma`) had already triggered it at 34 seconds.
- Two build messages are harmless. "The compiler differs" compares name and version text, and both compilers are GCC 13.3.0. "Skipping BTF generation" is about optional debugging information.

**How we know:** Measured. [evidence/02-first-module/](../evidence/02-first-module/), in particular `build.txt`, `dmesg.txt` and `signature-check.txt`.

**What it changes:**

- A missing warning is worth checking, not assuming. Here the check took one `dmesg` search.
- Unsigned modules load on this board (`sig_enforce` is `N`), so module signing is not needed for this project.
- The same build messages will appear for every module we build; they can be ignored.

---

## Entry 11: The driver and the device description are separate, and meet in the kernel (2026-12-28)

Notes from the first half of step 3: the overlay is installed and the Pi has rebooted, but the driver is not loaded yet.

**What we learned:**

Step 3 builds two files with two tools:

| Command | Input | Output | What it is |
|---|---|---|---|
| `make` | `p4-gpio-demo.c` | `p4-gpio-demo.ko` | The driver: code the kernel runs |
| `dtc` | `p4-gpio-demo-overlay.dts` | `p4-gpio-demo.dtbo` | The device description: data, no code |

What happens at boot with `dtoverlay=p4-gpio-demo` in `config.txt`:

1. The Pi's firmware starts before Linux. It reads `config.txt` and loads the board's base device tree.
2. It loads our `.dtbo` and merges the node into that tree. The `&gpio` reference becomes the number (phandle) of the real GPIO controller.
3. It starts the kernel and hands it the merged tree, visible at `/proc/device-tree`.
4. The kernel creates a platform device for our node, because the node has a `compatible` string.
5. No driver for that string is registered, so the device waits. The `.ko` in the home folder plays no part in the boot.

Loading the driver later completes the match: the kernel compares its `compatible` list with the waiting device and calls `probe`.

How to check each stage:

| Question | Command | Result on the board |
|---|---|---|
| Is the overlay requested? | `grep -n p4-gpio-demo /boot/firmware/config.txt` | `61:dtoverlay=p4-gpio-demo` |
| Was it applied? | `tr -d '\0' < /proc/device-tree/p4-gpio-demo/compatible; echo` | `p4-display,gpio-demo` |
| Was a device created? | `ls /sys/bus/platform/devices/p4-gpio-demo/` | The folder exists |
| Does it have a driver? | Look for an entry named `driver` in that folder | None yet |

The second check matters most. The first shows only that we asked for the overlay.

**What went wrong:**

- The reboot also changed the kernel, from `6.8.0-1064` to `6.8.0-1068`. Installing `linux-headers-raspi` in step 1 had brought in the new kernel as well, and this was the first reboot since. Entry 8 guessed that automatic updates would do this; the cause was our own install command. The `.ko` built before the reboot is stamped for 1064 and must be rebuilt.
- The line that sets `E` for step 3 was skipped, so the build output went into step 2's evidence folder on the Pi and overwrote its `build.txt`. The original was safe in git.

**How we know:** Measured, on the Pi: the commands above, the first number in `demo-gpios` (`7`) matching the GPIO controller's phandle, `uname -r`, the module's `vermagic`, the apt log and the shell history. The firmware's part in items 1 to 3 is general knowledge of how the Pi boots; we observed only its result.

**What it changes:**

- Run `uname -r` after every reboot, and rebuild if it changed.
- Run `echo $E` before saving evidence. It is lost at every logout and reboot.

---

## Entry 12: A kernel update breaks a hand-built module, and why (2026-12-28)

**What we learned:**

After the reboot into `6.8.0-1068`, we tried to load the module built for `6.8.0-1064`. The kernel refused it:

```
insmod: ERROR: could not insert module p4-gpio-demo.ko: Invalid module format
p4_gpio_demo: disagrees about version of symbol module_layout
```

The refusal was predicted, but the reason was not. We expected a complaint about the version text. The kernel has two checks:

| Check | What it compares |
|---|---|
| Symbol versions (`modversions`) | A checksum for each kernel function or structure the module uses. `module_layout` covers the kernel's core module structures |
| `vermagic` | Text: the kernel version plus some build options |

The checksum check runs first, and it failed. When a module carries checksums, the kernel also skips the version number at the start of `vermagic` and compares only the build options after it. So the text "1064" was never the deciding factor. A checksum mismatch matters because the module could read or write the wrong place in kernel memory.

Rebuilding with `make clean` and `make` against the 1068 headers fixed it.

**What this means for the display driver:** a driver built and installed by hand stops loading after a kernel update, at the next reboot. The Pi still boots, but the screen stays black. Installed modules live in `/lib/modules/<version>/`, so a new kernel does not even look at the old kernel's copy. Drivers shipped by Ubuntu are unaffected, because each kernel package has its own build of them.

| Solution | How it works | In this project |
|---|---|---|
| DKMS | Keeps the source on the Pi and rebuilds the driver whenever a kernel is installed | Step 11 |
| Driver in mainline Linux | Built with every kernel | Step 13, optional |
| Hold the kernel | Stops kernel updates, including security fixes | During development only |

DKMS needs headers for each new kernel, which `linux-headers-raspi` provides. It repeats the build but cannot adapt the code: if a kernel function changes, the driver must be edited.

To hold the kernel, and to release it again in step 11:

```
sudo apt-mark hold linux-image-raspi linux-headers-raspi
sudo apt-mark unhold linux-image-raspi linux-headers-raspi
```

**How we know:**

- Measured: `stale-insmod.txt` and `stale-dmesg.txt` in [evidence/03-dt-bound-driver/](../evidence/03-dt-bound-driver/).
- From source: the order of the checks (`early_mod_check` in `kernel/module/main.c`) and the skipped version number (`same_magic` in `kernel/module/version.c`), in the Ubuntu noble `linux-raspi` tree.
- Assumed: the DKMS behaviour, until step 11 tests it.

**What it changes:** Step 11 is a requirement for a dependable display, not a finishing touch.

---

## Entry 13: The kernel matched our driver to our device and called probe (2026-12-28)

**What we learned:**

Loading the rebuilt module was enough to drive the pin. Before and after `sudo insmod p4-gpio-demo.ko`:

| Where we looked | Before | After |
|---|---|---|
| Device folder in `/sys/bus/platform/devices/p4-gpio-demo/` | No `driver` entry | `driver -> .../drivers/p4-gpio-demo` |
| `gpioinfo`, line 17 | `unused input` | `"p4-gpio-demo" output [used]` |
| `/sys/kernel/debug/gpio` | Not recorded | `out hi` |
| Kernel log | Nothing | `p4-gpio-demo p4-gpio-demo: probed: demo pin driven high` |

- `insmod` only loads code. We never told it which device or pin to use: the kernel found the waiting device, and the overlay supplied the pin number.
- `probe` ran less than 1 ms after the module was loaded.
- In the log line, the first name is the driver and the second is the device.
- The device folder has a `supplier:platform:fe200000.gpio` entry. The kernel read `demo-gpios` and worked out by itself that our device depends on the GPIO controller, so it can make sure the controller is ready first.
- The debug file calls the pin `gpio-529`, because GPIOs are numbered across all controllers and this one starts at 512 (512 + 17). Drivers ask for a pin by name to avoid depending on that number.

**How we know:** Measured. `device-before.txt`, `device-loaded.txt`, `gpio-before.txt`, `gpio-loaded.txt` and `level-loaded.txt` in [evidence/03-dt-bound-driver/](../evidence/03-dt-bound-driver/). The voltage on header pin 11 has not been measured.

**What it changes:** The panel driver will bind in the same way, on the DSI bus instead of the platform bus, with its reset pin supplied by the overlay.

---

## Entry 14: Step 3 done; unloading the driver releases the pin (2026-12-28)

**What we learned:**

- `sudo rmmod p4-gpio-demo` made the kernel call `remove`, which drove the pin low. The `driver` entry disappeared from the device folder, and `gpioinfo` showed line 17 as `unused`.
- The device stayed. It comes from the overlay, so it exists with or without a driver.
- `remove` has no code to release the pin. The driver claimed it with `devm_gpiod_get`, so the kernel releases it once `remove` has finished.
- Line 17 now reads `unused output`; it was `unused input` at the start. Releasing a pin gives up ownership but does not restore its earlier direction.

How [02-gpio-demo/p4-gpio-demo.c](../02-gpio-demo/p4-gpio-demo.c) is put together:

| Part | What it does |
|---|---|
| `module_platform_driver` | Replaces `module_init` and `module_exit`. It generates both, and all they do is register and unregister the driver |
| `p4_gpio_demo_of_match` | The `compatible` strings this driver handles. The empty entry ends the list |
| `MODULE_DEVICE_TABLE` | Stores that list in the `.ko`, so an installed module can be loaded automatically when its device appears |
| `probe` | Called once per matching device. Gets the pin, sets it high, stores it with the device, returns 0 for success |
| `remove` | Called when the driver or device goes away. Fetches the stored pin and drives it low |

**How we know:** Measured. `device-after.txt`, `gpio-after.txt` and `dmesg.txt` in [evidence/03-dt-bound-driver/](../evidence/03-dt-bound-driver/). From source: the driver code.

**What it changes:** The panel driver must put the panel into a safe state in its own code before it goes away. Automatic release does not do that.

---

## Entry 15: Step 5 done; the touch chip is a GT911, and the ribbon is right (2026-12-28)

**What we learned:**

- With only the ribbon connected, a device answers at address `5d` on I2C bus 10. Its product ID register (`0x8140`) reads `0x39 0x31 0x31 0x00`, the text "911", so it is a GT911.
- Reading a register over I2C takes two parts: write the register's address, then read the data. `i2ctransfer` does by hand what the touch driver does in code.
- The chip can only reply if 3.3 V, ground and both I2C lines are on the right pins. So the scan also proves the ribbon's orientation and contact, without a multimeter. It does not test the display data lines.
- The I2C lines work at the standard speed with the pull-up resistors already in the hardware.
- `dtparam i2c_csi_dsi=on` failed with "Unknown parameter". The overlay README on the board lists that name, but the device tree Ubuntu ships does not define it. `i2c_vc` is the one that exists; it enables the same controller with both of its branches, bus 0 and bus 10.

**How we know:** Measured: `scan.txt` and `product-id.txt` in [evidence/05-touch-chip-by-hand/](../evidence/05-touch-chip-by-hand/), and the parameter names in `/proc/device-tree/__overrides__`. From source: the adapter schematic, for how the touch chip is powered.

The display, adapter and ribbon also worked with the P4 board after an earlier attempt on a Pi, so the hardware is known to be good. That attempt showed no picture, as expected without a driver.

**What it changes:** Check a parameter name against the running device tree, not only the README. Steps 4 and 5 now use `i2c_vc` and describe the check without a multimeter.

---

## Entry 16: Step 4 done; the display is wired and powered (2026-12-28)

**What we learned:**

- With ground, reset and 5 V added to the ribbon, the backlight comes on and the Pi boots normally.
- The Pi's supply copes with the display: the firmware reports no low-voltage or throttling events (`throttled=0x0`).
- The touch chip still answers at `5d`.
- There is no picture, as expected. The adapter holds the panel in reset until a driver raises GPIO17.

**How we know:** Measured: `boot-check.txt` in [evidence/04-wiring-power/](../evidence/04-wiring-power/). The backlight was seen by eye. No voltages were measured, because no multimeter was available.

**What it changes:** The reset wire is the one connection still unproven. If step 8 gives a black screen, check that wire first.

---

## Entry 17: How the overlay source file works (2026-12-28)

Notes from walking through [02-gpio-demo/p4-gpio-demo-overlay.dts](../02-gpio-demo/p4-gpio-demo-overlay.dts). The file holds data, not code: it describes one device to the kernel.

**What we learned:**

| Piece | What it means |
|---|---|
| `/dts-v1/;` | The file format version. Every `.dts` starts with it |
| `/plugin/;` | This is an overlay, an addition to an existing tree. It may use names it does not define, such as `&gpio` |
| Outer `compatible = "brcm,bcm2835"` | Which boards the overlay is for. Pi overlays use this name by convention, even for the Pi 4 |
| `fragment@0` | One change to the tree. An overlay can have several |
| `target-path = "/"` | Where the change goes: the top level of the tree |
| `__overlay__ { }` | Everything inside is merged into the tree at that place |
| `p4-gpio-demo { }` | The device. Its name becomes the folder in `/proc/device-tree/` |
| Inner `compatible = "p4-display,gpio-demo"` | What the device is. The kernel matches it to the driver's list |
| `demo-gpios = <&gpio 17 0>` | The pin it uses. The driver asks for `"demo"` and the kernel adds `-gpios` |

**The two `compatible` lines.** The file has two, and only the inner one finds the driver:

| Line | Sits in | Describes | Merged into the tree |
|---|---|---|---|
| 16, `"brcm,bcm2835"` | The outer `/ { }` | The board | No, it is outside `__overlay__` |
| 24, `"p4-display,gpio-demo"` | `p4-gpio-demo { }` | The device | Yes |

For a device of our own the inner string can be anything, as long as the overlay and driver use exactly the same one. If they differ, the device still appears but `probe` never runs.

**The three values in `<&gpio 17 0>`:**

| Value | Meaning | In the Pi's memory |
|---|---|---|
| `&gpio` | Which GPIO controller | `00000007` |
| `17` | Which pin | `00000011`, 17 in hexadecimal |
| `0` | Active high: "on" means 3.3 V | `00000000` |

`dtc` cannot know the controller's number, so it leaves a blank and records that `&gpio` belongs there. The Pi's firmware fills it in at boot. This is why `/plugin/` and the `-@` option are needed.

**How we know:** From source: the overlay and driver files. Measured: the three values, read from `/proc/device-tree/p4-gpio-demo/demo-gpios` on the Pi, with `7` matching the GPIO controller's phandle.

**What it changes:** The touch overlay in step 6 has the same structure, with these differences:

| | GPIO demo | GT911 touch |
|---|---|---|
| Added under | The top level, `/` | The display's I2C bus |
| `compatible` | Our own name | `goodix,gt911`, which the existing driver looks for |
| Address | None | `reg = <0x5d>` |
| Driver | Ours | Already in Ubuntu |

---

## Entry 18: When a `.dts` alone is enough (2026-12-28)

**What we learned:**

The GPIO demo needed a `.dts`, a `.c` and a `Makefile`. The touch chip needs only the `.dts`, because Linux already has a driver for it.

| File | GPIO demo | GT911 touch |
|---|---|---|
| `.dts` (describes the device) | We wrote it | We wrote it |
| `.c` (the driver) | We wrote it | Already written, part of Linux |
| `Makefile` (builds the driver) | We wrote it | Not needed |
| `.ko` (the built driver) | We built it | Already on the Pi, built by Ubuntu |

- The `.c` file is not on the Pi, only the built `goodix_ts.ko.zst`. The source is `drivers/input/touchscreen/goodix.c` in the kernel tree.
- That driver has the same parts as ours: a list of `compatible` strings, `probe`, `remove` and a registration line. It is an `i2c_driver` where ours is a `platform_driver`, because the chip sits on an I2C bus.
- The `.dts` is always our job. It describes our wiring, which Ubuntu cannot know.

**How we know:** Measured: `modinfo goodix_ts` on the Pi lists `goodix,gt911`. From source: `goodix.c` in the Ubuntu noble `linux-raspi` tree.

**What it changes:** The rule for new hardware: if Linux has a driver for the chip, write only the `.dts`; if not, write all three. The panel in step 7 is the second case.

---

## Entry 19: Would the 2-lane panel support be accepted into Linux? (2026-12-28)

**What we learned:** It would be useful and has a fair chance, but acceptance is up to the maintainers.

In its favour:

- The only mainline driver for this display chip, `panel-lxd-m9189a.c`, still supports 4 lanes only. A web search found no pending 2-lane patch, though it may have missed one.
- Another panel driver, `panel-ilitek-ili9881c.c`, supports 2-lane and 4-lane panels in one file, so there is an approach to follow.
- We have the hardware to test on.

What reviewers will expect:

| Expectation | For us |
|---|---|
| Extend the existing driver | Our own driver is for learning; the patch is a rewrite on top of theirs |
| Code for current Linux | Port from the 6.8 style, and test on a recent kernel |
| The real panel name | AML070JGI50-07403L. Its maker, Amelin, is not in the kernel's vendor list and must be added |
| A device tree description | A small addition in the kernel's required format |
| Replies to review comments | Probably several rounds |

The kernel's rules on tools and AI:

- The submitter must understand the whole patch and be able to defend it.
- If a tool wrote a meaningful part, the submission must say so. A maintainer may look more closely, or decline.
- Only a person can add the `Signed-off-by` line. An AI assistant must not.

**How we know:** From source, in mainline Linux on 2026-12-28: the two drivers, `vendor-prefixes.yaml`, `Documentation/process/generated-content.rst` and `coding-assistants.rst`. Assumed: the chance of acceptance and the number of review rounds.

**What it changes:** Decide on step 13 after step 8, once there is a picture. Nothing depends on it: DKMS in step 11 keeps the display working either way. Check any employer rules on open-source contributions first.

---

## Entry 20: Step 6 done; touch works, turned by 180° (2026-12-28)

**What we learned:**

- One `.dts` file was enough. At boot the kernel created device `10-005d`, loaded `goodix_ts` by itself, and the driver read the chip's ID (`911`, version `1060`).
- Touches arrive at `/dev/input/event0`. How to read them:

| Event | Meaning |
|---|---|
| `BTN_TOUCH` 1, then 0 | Finger down, then up |
| `ABS_MT_POSITION_X`, `ABS_MT_POSITION_Y` | Position: 0 to 1023 across, 0 to 599 down |
| `ABS_MT_TRACKING_ID` | A number for each touch; `-1` means the finger was lifted |
| `ABS_MT_SLOT` | Which finger. The range 0 to 4 means up to five at once |
| `SYN_REPORT` | End of one update |

- As the display was held, top left read (1019, 577) and top right read (12, 588). Both axes are reversed, so the touch is turned by 180°.
- Reversed on one side only is impossible. The first four-corner test seemed to show that, which meant the taps were made in a different order from the one noted. A shorter test with two taps settled it.
- The "supply not found, using dummy regulator" messages are harmless. We did not describe the chip's power supply because it is always on.

**How we know:** Measured: [evidence/06-touch-input/](../evidence/06-touch-input/). From source: Espressif's board code (`esp32_p4_function_ev_board.c` in esp-bsp) reverses both axes for the touch and for the picture.

**What it changes:** The overlay stays as it is for now. Espressif turning both by the same amount suggests that touch and picture already agree, and that the display was only held upside down. What matters is whether touch matches the picture, which step 8 will show.

---

## Entry 21: Step 7 done; Linux knows our panel (2026-12-28)

**What we learned:**

- A picture needs two drivers. `vc4`, already in Ubuntu, runs the Pi's display hardware. Our `panel-ek79007` knows this one panel: its size, its timing and, from step 8, how to switch it on.
- How [04-panel/panel-ek79007.c](../04-panel/panel-ek79007.c) is put together:

| Part | What it does |
|---|---|
| `ek79007_mode` | The video mode: 1024 × 600 plus the invisible margins, 1312 × 635 in total, at 50 MHz |
| `get_modes` | Hands that mode to the display system when asked |
| `probe` | Sets 2 lanes and 24-bit colour, registers the panel, then tells `vc4` it is ready (`mipi_dsi_attach`) |
| `remove` | Undoes `probe` in the reverse order |

- In the overlay, a pair of `remote-endpoint` lines link the Pi's end of the video connection to the panel's end, and back. `vc4` follows that link to find our driver.
- The kernel log mentions "Fixed dependency cycle(s)" for the DSI output and the panel. That is the same pair of links pointing at each other. The kernel handles it, and it is harmless.
- `sudo make install` puts the `.ko` in `/lib/modules/<version>/updates/` and runs `depmod`, which updates the list of drivers and the devices they handle. After that the kernel loads our driver by itself at boot.
- The Pi chose exactly the link speed we planned: 600 Mbps per lane.
- `vc4` starts only when every enabled output is ready. If our driver is missing, HDMI stops working too. SSH is not affected.

**How we know:** Measured: [evidence/07-panel-skeleton/](../evidence/07-panel-skeleton/). From source: `vc4` waiting for the panel, in `vc4_dsi.c` and `vc4_drv.c`; we have not tested it by removing the driver.

**What it changes:** The overlay, the link between the two drivers, the mode and the link speed are known to be good. The Pi is already sending a picture. If step 8 gives a black screen, the fault is in the reset wire or the start-up commands.

---

## Open questions

| Question | How it will be answered |
|---|---|
| Does the touch orientation match the picture? | Compare them once there is a picture, steps 8 and 10 |
| Which exact porch values give a stable picture at 600 Mbps? | Bring-up in step 8 |
| Is driving the 1.8 V panel's reset pin from a 3.3 V GPIO acceptable long-term? | The P4 board does the same; check the datasheet's input levels |
| Do custom `.dtbo` files survive an Ubuntu kernel update? | Check after the first update, step 11 |
| Does the Pi 3B+ clock source run at 2 GHz? | Read `clk_summary` on a 3B+, step 12 |
