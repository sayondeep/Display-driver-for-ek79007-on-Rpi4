# Development steps

Each step lists its goal, the commands to run, and how to tell it worked. Run the steps in order.

Commands run on the Pi unless a step says "on the Mac". Replace `<pi-address>` with the Pi's IP address or hostname.

**How far the commands have been checked.** Only step 1 has been checked against the real board, and only to the extent that the package names exist in its apt sources. Everything from step 2 onwards is written from the kernel sources and schematics and has not been run yet. When a command turns out wrong, fix it here and note it in the [learning log](learning-log.md).

| Step | What | State |
|---|---|---|
| 0 | Feasibility study | Done |
| 1 | Board setup and build tools | In progress |
| 2 | First kernel module | Not started |
| 3 | Wiring and power check | Not started |
| 4 | Find the touch controller | Not started |
| 5 | Touch input | Not started |
| 6 | Panel driver and overlay | Not started |
| 7 | Backlight dimming | Not started |
| 8 | Install for every boot | Not started |
| 9 | Port to the Pi 3B+ (optional) | Not started |
| 10 | Send the 2-lane change upstream (optional) | Not started |

---

## Working with the repository

All code lives in this repository. Edit it on the Mac, copy it to the Pi, and build on the Pi.

| Folder | Contents | Added in |
|---|---|---|
| `hello/` | First kernel module | Step 2 (present) |
| `overlays/` | Device tree overlay sources (`.dts`) | Steps 5 to 7 |
| `driver/` | Panel driver module | Step 6 |
| `docs/` | These steps and the learning log | Present |

To copy the repository to the Pi, run this on the Mac from the repository root:

```
rsync -av --exclude .git ./ ubuntu@<pi-address>:~/Rpi3-P4-Display/
```

Later steps call this "sync the repository". Build output (`.ko`, `.o`, `.dtbo`) stays on the Pi and is listed in `.gitignore`.

---

## Step 0: Feasibility study (done)

The question was whether the P4 kit's display can run from a Pi's DSI connector. It can, with a custom panel driver. The findings are in the [learning log](learning-log.md), entry 1 to entry 4.

---

## Step 1: Board setup and build tools

**Goal:** a Pi that can build kernel modules for its own running kernel.

The board is a Raspberry Pi 4 Model B with Ubuntu Server 24.04.5 LTS on a USB drive, connected by Ethernet.

1. Log in from the Mac:

   ```
   ssh ubuntu@<pi-address>
   ```

2. Record what is running. These values go in the learning log if they ever change:

   ```
   tr -d '\0' < /proc/device-tree/model; echo
   head -4 /etc/os-release
   uname -r
   ```

   Expected: `Raspberry Pi 4 Model B Rev 1.5`, `Ubuntu 24.04.5 LTS`, `6.8.0-1064-raspi`.

3. Install the build tools and kernel headers:

   ```
   sudo apt update
   sudo apt install -y build-essential linux-headers-$(uname -r) linux-headers-raspi
   ```

4. Install the test tools:

   ```
   sudo apt install -y device-tree-compiler i2c-tools evtest libdrm-tests gpiod git
   ```

   | Package | Used for |
   |---|---|
   | `device-tree-compiler` | `dtc`, compiles overlays |
   | `i2c-tools` | `i2cdetect`, finds the touch controller |
   | `evtest` | prints touch events |
   | `libdrm-tests` | `modetest`, drives the display without a desktop |
   | `gpiod` | `gpioset`, toggles the reset pin by hand |

5. Check the result:

   ```
   gcc --version | head -1
   ls /lib/modules/$(uname -r)/build/Makefile
   ```

**Done when:** the first command prints a GCC version and the second prints the path with no error.

Do not run `sudo apt upgrade` in the middle of the project. A kernel update means installing matching headers, rebooting and rebuilding the module.

---

## Step 2: First kernel module

**Goal:** prove the toolchain works by building, loading and unloading a module that only prints a message.

The code is in [hello/](../hello/): `hello.c` and a `Makefile`. The `Makefile` names the module (`obj-m += hello.o`) and hands the rest to the kernel's own build system.

1. Sync the repository to the Pi, as described in "Working with the repository" above.

2. Build:

   ```
   cd ~/Rpi3-P4-Display/hello
   make
   ```

3. Load it, read the kernel log, unload it:

   ```
   sudo insmod hello.ko
   sudo dmesg | tail -3
   sudo rmmod hello
   sudo dmesg | tail -2
   ```

**Done when:** the log shows `hello: loaded` and then `hello: unloaded`.

The first load also prints a "module verification failed ... tainting kernel" line. That is expected: this kernel checks module signatures but does not require them.

---

## Step 3: Wiring and power check

**Goal:** the display is connected safely and its backlight and supply rails come up.

Power the Pi off before connecting or disconnecting anything.

### 3.1 Ribbon cable

Use the LCD ribbon cable from the P4 kit (the "reverse direction" one, with contacts on opposite faces at the two ends). It goes from J3 on the adapter board to the Pi connector marked DISPLAY.

The other cable type mirrors the pin order, which connects the Pi's 3.3 V to the adapter's ground. Check with a multimeter before the first power-up, with the Pi unpowered and only the ribbon connected:

| Measure between | Expected |
|---|---|
| Adapter ground (J6 pin 2) and Pi ground (header pin 6) | Continuity |
| Adapter ground (J6 pin 2) and Pi 3.3 V (header pin 1) | No continuity |

### 3.2 Jumper wires

The J6 header on the adapter carries the signals that are not on the ribbon. The Pi GPIO choices below are a proposal; they avoid the pins that this board's `config.txt` already uses for I2C, SPI and the serial port.

| Adapter J6 pin | Signal | Pi header pin | Needed |
|---|---|---|---|
| 1 | 5 V in | 2 (5 V) | Yes, unless the adapter's USB-C port is powered instead |
| 2 | GND | 6 (GND) | Yes |
| 6 | RESET_LCD | 11 (GPIO17) | Yes. The adapter pulls this low, so the panel stays in reset until the Pi drives it high |
| 5 | LED_CTRL (PWM) | 12 (GPIO18) | No. Leave unconnected until step 7; the backlight is on by default |
| 7 | INT_TP | 13 (GPIO27) | Optional. The touch driver polls if it is absent |
| 8 | RESET_TP | 15 (GPIO22) | Optional. The adapter pulls it high |
| 3, 4 | UPDN, SHLR | none | No. Scan-direction straps, already set on the adapter |

Go by the pin numbers in the adapter schematic and confirm them against the labels printed on the board.

### 3.3 Power-up check

1. Power the Pi on.

2. The backlight should light as soon as 5 V reaches the adapter. No picture is expected yet.

3. Measure the adapter's test points against ground:

   | Test point | Rail | Expected |
   |---|---|---|
   | TP5 | LCD_VDD | 1.8 V |
   | TP4 | LCD_AVDD | 9.6 V |
   | TP2 | LCD_VGH | 18 V |
   | TP1 | LCD_VGL | −6 V |
   | TP3 | LCD_VCOM | about 3.15 V |

4. Check that the Pi can drive the reset line. This holds the pin high until Ctrl-C:

   ```
   sudo gpioset --mode=wait gpiochip0 17=1
   ```

   Measure RESET_LCD on J6 pin 6: about 3.3 V while the command runs, 0 V after Ctrl-C.

**Done when:** the backlight is on, the five rails are in range, and the reset line follows the command.

---

## Step 4: Find the touch controller

**Goal:** confirm which touch chip is fitted and at which address, before writing any overlay for it.

The touch chip is powered from the ribbon's 3.3 V and its I2C lines are on ribbon pins 11 and 12. On the Pi these are the display I2C bus, which is switched off by default.

1. Back up the boot configuration once:

   ```
   sudo cp /boot/firmware/config.txt /boot/firmware/config.txt.orig
   ```

2. Enable the display I2C bus:

   ```
   echo 'dtparam=i2c_csi_dsi=on' | sudo tee -a /boot/firmware/config.txt
   sudo reboot
   ```

3. After the reboot, list the buses and scan the new one. On this board the display bus is expected to be number 10:

   ```
   i2cdetect -l
   sudo i2cdetect -y 10
   ```

**Done when:** a device appears in the scan. A GT911 answers at `5d` or `14`. Write the address in the learning log.

If nothing appears, check the ribbon seating and the 3.3 V on the adapter, then try with RESET_TP (J6 pin 8) unconnected.

---

## Step 5: Touch input

**Goal:** touches arrive in Linux as input events.

The kernel already ships a Goodix driver (`goodix_ts`). The stock `goodix` overlay targets a different I2C bus and address, so this project adds its own overlay.

Files added to the repository in this step: `overlays/p4-display-touch-overlay.dts`.

1. Sync the repository to the Pi.

2. Compile and install the overlay:

   ```
   cd ~/Rpi3-P4-Display/overlays
   dtc -@ -I dts -O dtb -o p4-display-touch.dtbo p4-display-touch-overlay.dts
   sudo cp p4-display-touch.dtbo /boot/firmware/overlays/
   echo 'dtoverlay=p4-display-touch' | sudo tee -a /boot/firmware/config.txt
   sudo reboot
   ```

3. Check that the driver bound to the chip:

   ```
   lsmod | grep goodix
   sudo dmesg | grep -i goodix
   ```

4. Watch the events. Pick the Goodix device from the list, then touch the screen:

   ```
   sudo evtest
   ```

**Done when:** `evtest` prints `ABS_MT_POSITION_X` and `ABS_MT_POSITION_Y` values that change as a finger moves, with X in 0 to 1023 and Y in 0 to 599.

If the axes are swapped or mirrored, that is fixed with properties in the overlay (`touchscreen-swapped-x-y`, `touchscreen-inverted-x`, `touchscreen-inverted-y`), not in code.

---

## Step 6: Panel driver and overlay

**Goal:** a picture on the display.

This is the main piece of work. The driver is a small kernel module that resets the panel, sends its start-up commands over DSI, and tells the Pi's display stack which video timing to use.

Files added to the repository in this step: `driver/panel-ek79007.c`, `driver/Makefile`, `overlays/p4-display-panel-overlay.dts`.

### 6.1 What the driver must do

| Requirement | Value | Source |
|---|---|---|
| Data lanes | 2 | Adapter schematic; Pi connector |
| Select 2-lane mode | Write `0x10` to register `B2h` | Datasheet, register RB2h |
| Other start-up commands | Gamma registers `80h` to `86h`, sleep-out, 120 ms wait, display-on | Espressif's ESP-IDF driver |
| Reset pin | Low, then high, with the delays in the datasheet power-on sequence | Datasheet section 10.1 |
| Pixel format | RGB888 | Panel datasheet |
| Pixel clock | At most 50 MHz, so the link runs at 600 Mbps per lane | Learning log, entry 3 |
| Kernel API | The 6.8 style (`drm_panel_init`, `mipi_dsi_dcs_write_seq`) | Learning log, entry 4 |

### 6.2 Build and try the module

1. Sync the repository to the Pi.

2. Build:

   ```
   cd ~/Rpi3-P4-Display/driver
   make
   ```

3. Install the module so the kernel can load it automatically at boot:

   ```
   sudo make -C /lib/modules/$(uname -r)/build M=$PWD modules_install
   sudo depmod -a
   ```

   Warnings about a missing signing key are expected here.

4. Compile and install the overlay:

   ```
   cd ~/Rpi3-P4-Display/overlays
   dtc -@ -I dts -O dtb -o p4-display-panel.dtbo p4-display-panel-overlay.dts
   sudo cp p4-display-panel.dtbo /boot/firmware/overlays/
   echo 'dtoverlay=p4-display-panel' | sudo tee -a /boot/firmware/config.txt
   sudo reboot
   ```

### 6.3 Check and debug

Keep an HDMI monitor or the SSH session available; the display may stay black on the first attempts.

1. Did the driver load and bind?

   ```
   lsmod | grep ek79007
   sudo dmesg | grep -i -E "dsi|panel|ek79007|vc4"
   ```

2. Does the display stack see a DSI output and its mode?

   ```
   ls /sys/class/drm/
   cat /sys/class/drm/card*-DSI-1/status
   cat /sys/class/drm/card*-DSI-1/modes
   ```

   Expected: an entry ending in `DSI-1`, status `connected`, mode `1024x600`.

3. What link speed did the Pi choose?

   ```
   sudo grep -E "plld |dsi1" /sys/kernel/debug/clk/clk_summary
   ```

4. Show a test pattern. List the connectors first and note the DSI connector's id:

   ```
   sudo modetest -M vc4 -c
   sudo modetest -M vc4 -s <connector-id>:1024x600
   ```

**Done when:** the boot console text appears on the display and `modetest` shows colour bars.

Common failure causes, in the order worth checking:

| Symptom | Likely cause |
|---|---|
| No `DSI-1` entry | Overlay not loaded, or module not found at boot |
| `DSI-1` present, screen black | Panel still in reset, or the 2-lane command did not arrive |
| Picture rolls, tears or flickers | Video timing outside the panel's limits |
| Wrong colours | Pixel format mismatch |

To back out, remove the `dtoverlay=p4-display-panel` line from `/boot/firmware/config.txt` and reboot. If the Pi does not boot, edit that file with the USB drive plugged into the Mac.

---

## Step 7: Backlight dimming

**Goal:** brightness is adjustable from Linux.

Until this step the backlight runs at full brightness, because the adapter pulls LED_CTRL high.

1. Connect LED_CTRL (J6 pin 5) to the Pi's GPIO18 (header pin 12).

2. This board's `config.txt` has `dtparam=audio=on`. The analogue audio output uses both PWM channels, so it conflicts with a PWM backlight. Turn it off:

   ```
   sudo sed -i 's/^dtparam=audio=on/dtparam=audio=off/' /boot/firmware/config.txt
   ```

3. Add a PWM backlight node to the panel overlay, rebuild and reinstall it as in step 6.2, and reboot.

4. Change the brightness:

   ```
   ls /sys/class/backlight/
   cat /sys/class/backlight/*/max_brightness
   echo 50 | sudo tee /sys/class/backlight/*/brightness
   ```

**Done when:** the screen visibly dims and brightens as the value changes.

---

## Step 8: Install for every boot

**Goal:** the display and touch work after a cold boot with no manual steps, and survive routine maintenance.

1. Confirm the final `config.txt` lines:

   ```
   grep -n -E "p4-display|i2c_csi_dsi|audio" /boot/firmware/config.txt
   ```

2. Cold-boot the Pi and check all three functions:

   ```
   cat /sys/class/drm/card*-DSI-1/status
   sudo evtest
   cat /sys/class/backlight/*/brightness
   ```

3. After any kernel update, rebuild and reinstall the module (step 6.2, items 2 and 3) and confirm the two `.dtbo` files are still in `/boot/firmware/overlays/`.

**Done when:** two cold boots in a row bring up picture, touch and backlight control.

---

## Step 9: Port to the Pi 3B+ (optional)

**Goal:** the same driver on the board the project first targeted.

The 3B+ has the same connector and pinout. Its DSI clock source is believed to run at 2 GHz, not 3 GHz, so its available link speeds differ. Read it from the board first:

```
sudo grep -E "plld " /sys/kernel/debug/clk/clk_summary
```

If it reads 2 GHz, use a video timing whose pixel clock is at most 41.6 MHz, so the link lands on 500 Mbps per lane. The panel's minimum blanking (1114 × 610 total at 60 Hz) fits.

---

## Step 10: Send the 2-lane change upstream (optional)

**Goal:** a real kernel contribution.

The mainline driver `panel-lxd-m9189a.c` supports this chip in 4-lane mode only. The work is to port the 2-lane support to the current kernel API, add the device tree binding, run `scripts/checkpatch.pl`, and send the patches to the `dri-devel` mailing list.
