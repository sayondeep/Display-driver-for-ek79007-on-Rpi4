# Development steps

The commands for each step of the [plan](plan.md), in order. Each step lists its goal, the commands, how to tell it worked, and the evidence to save.

Commands run on the Pi unless a step says "on the Mac". Replace `<pi-address>` with the Pi's IP address or hostname.

**How far the commands have been checked.** Steps 1 to 11 have been run on the real board and passed. Everything from step 12 onwards is written from the kernel sources and schematics and has not been run yet. When a command turns out wrong, fix it here and note it in the [learning log](learning-log.md).

| Step | What | State |
|---|---|---|
| 0 | Feasibility study | Done |
| 1 | Build setup | Done 2026-12-28, [evidence](../evidence/01-build-setup/) |
| 2 | First module | Done 2026-12-28, [evidence](../evidence/02-first-module/) |
| 3 | A driver bound from the device tree | Done 2026-12-28 (pin voltage not measured), [evidence](../evidence/03-dt-bound-driver/) |
| 4 | Wiring and power | Done 2026-12-28 (no voltages measured), [evidence](../evidence/04-wiring-power/) |
| 5 | Talk to the touch chip by hand | Done 2026-12-28, [evidence](../evidence/05-touch-chip-by-hand/) |
| 6 | Touch input | Done 2026-12-28, [evidence](../evidence/06-touch-input/) |
| 7 | Panel driver skeleton | Done 2026-12-28, [evidence](../evidence/07-panel-skeleton/) |
| 8 | First picture | Done 2026-12-28 (no photo), [evidence](../evidence/08-first-picture/) |
| 9 | Backlight control | Done 2026-12-29 (no photos), [evidence](../evidence/09-backlight/) |
| 10 | Touch and picture together | Done 2026-12-29, [evidence](../evidence/10-touch-and-picture/) |
| 11 | Survives reboots and updates | Done 2026-12-29 (kernel update tested by hand, not yet a real one), [evidence](../evidence/11-reboots-updates/) |
| 12 | Port to the Pi 3B+ (optional) | Dropped 2026-12-29; the Pi 4 is the only target |
| 13 | Upstream the 2-lane support (optional) | Not started |

---

## Working with the repository

All code lives in this repository. Edit it on the Mac, copy it to the Pi, and build on the Pi.

Code folders are numbered in the order they are developed. Each holds everything for its piece: source, `Makefile`, and its device tree overlay source (`.dts`) where it has one.

| Folder | Contents | Added in |
|---|---|---|
| `01-hello/` | First kernel module | Step 2 (present) |
| `02-gpio-demo/` | Small driver bound from the device tree, and its overlay | Step 3 (present) |
| `03-touch/` | Touch overlay | Step 6 (present) |
| `04-panel/` | Panel driver module and its overlay | Steps 7 to 9 and 11 |
| `05-touch-paint/` | Finger-paint test program | Step 10 |
| `06-touch-wake/` | Background program that wakes the desktop on a tap | Step 14 |
| `evidence/` | Saved output and photos, one folder per step | Each step |
| `docs/` | Plan, these steps and the learning log | Present |

The two number series are different. Code folders count pieces of code; evidence folders use the step number. So the code in `01-hello/` has its evidence in `evidence/02-first-module/`, because building it is step 2.

**Sync the repository** to the Pi. On the Mac, from the repository root:

```
rsync -av --exclude .git ./ ubuntu@<pi-address>:~/Rpi3-P4-Display/
```

**Collect the evidence** back from the Pi. On the Mac, from the repository root:

```
rsync -av ubuntu@<pi-address>:~/Rpi3-P4-Display/evidence/ ./evidence/
```

Each step starts by setting a variable `E` to its evidence folder on the Pi. Commands that produce evidence end in `| tee $E/<file>`, which shows the output and saves it. Set `E` again after every login or reboot, and check it with `echo $E`; a leftover value sends output to the wrong step's folder.

Photos and videos are taken with a phone and copied into the same folder on the Mac.

Build output (`.ko`, `.o`, `.dtbo`) stays on the Pi and is listed in `.gitignore`.

**Finish a step** on the Mac: collect the evidence, add a short `README.md` to the step's evidence folder (what was run, the date, the result), add a learning-log entry, update the state table above, and commit.

---

## Step 0: Feasibility study (done)

The question was whether the P4 kit's display can run from a Pi's DSI connector. It can, with a custom panel driver. The findings are in the [learning log](learning-log.md), entry 1 to entry 4.

---

## Step 1: Build setup

**Goal:** a Pi that can build kernel modules for its own running kernel.

The board is a Raspberry Pi 4 Model B with Ubuntu Server 24.04.5 LTS on a USB drive, connected by Ethernet.

1. Log in from the Mac:

   ```
   ssh ubuntu@<pi-address>
   ```

2. Install the build tools and kernel headers:

   ```
   sudo apt update
   sudo apt install -y build-essential linux-headers-$(uname -r) linux-headers-raspi
   ```

3. Install the test tools:

   ```
   sudo apt install -y device-tree-compiler i2c-tools evtest libdrm-tests gpiod git
   ```

   | Package | Used for |
   |---|---|
   | `device-tree-compiler` | `dtc`, compiles overlays |
   | `i2c-tools` | `i2cdetect` and `i2ctransfer`, talk to the touch chip |
   | `evtest` | prints touch events |
   | `libdrm-tests` | `modetest`, drives the display without a desktop |
   | `gpiod` | `gpioinfo` and `gpioset`, inspect and toggle GPIO pins |

4. Check the result and save it as evidence:

   ```
   E=~/Rpi3-P4-Display/evidence/01-build-setup; mkdir -p $E
   {
     tr -d '\0' < /proc/device-tree/model; echo
     head -4 /etc/os-release
     uname -r
     gcc --version | head -1
     ls /lib/modules/$(uname -r)/build/Makefile
   } 2>&1 | tee $E/setup.txt
   ```

**Done when:** the output shows `Raspberry Pi 4 Model B Rev 1.5`, `Ubuntu 24.04.5 LTS`, `6.8.0-1064-raspi`, a GCC version, and the Makefile path with no error.

**Evidence:** `setup.txt`.

`linux-headers-raspi` can bring in a newer kernel along with its headers. That kernel starts at the next reboot, and modules built before it must be rebuilt.

To avoid further kernel changes during development, hold the kernel. Step 11 releases it:

```
sudo apt-mark hold linux-image-raspi linux-headers-raspi
```

---

## Step 2: First module

**Goal:** prove the toolchain works by building, loading and unloading a module that only prints a message.

The code is in [01-hello/](../01-hello/): `hello.c` and a `Makefile`. The `Makefile` names the module (`obj-m += hello.o`) and hands the rest to the kernel's own build system.

1. Sync the repository to the Pi.

2. Build:

   ```
   E=~/Rpi3-P4-Display/evidence/02-first-module; mkdir -p $E
   cd ~/Rpi3-P4-Display/01-hello
   make 2>&1 | tee $E/build.txt
   ```

3. Look at what was built:

   ```
   modinfo hello.ko | tee $E/modinfo.txt
   ```

4. Load it, confirm it is loaded, unload it, and save the kernel log lines:

   ```
   sudo insmod hello.ko
   lsmod | grep hello | tee $E/lsmod.txt
   sudo rmmod hello
   sudo dmesg | grep "hello:" | tee $E/dmesg.txt
   ```

**Done when:** `dmesg.txt` contains `hello: loaded` followed by `hello: unloaded`.

**Evidence:** `build.txt`, `modinfo.txt`, `lsmod.txt`, `dmesg.txt`.

Messages that look like problems and are not:

| Message | Where | Why it is harmless |
|---|---|---|
| "the compiler differs from the one used to build the kernel" | Build | Both are GCC 13.3.0; the check compares the full name and version text |
| "Skipping BTF generation ... due to unavailability of vmlinux" | Build | Optional debugging information that needs the full kernel image |
| "loading out-of-tree module taints kernel" | Kernel log, once per boot | A marker for bug reports; the kernel runs the same |

This kernel checks module signatures but does not require them, so the unsigned module loads.

---

## Step 3: A driver bound from the device tree

**Goal:** a driver of your own that the kernel matches to a device described in an overlay, and that controls a real pin.

Nothing is connected to the display yet. The pin is GPIO17 (header pin 11), the one the panel driver will later use for reset.

The code is in [02-gpio-demo/](../02-gpio-demo/) (`p4-gpio-demo.c`, a `Makefile` and the overlay source [p4-gpio-demo-overlay.dts](../02-gpio-demo/p4-gpio-demo-overlay.dts)).

What the pieces do:

| Piece | Role |
|---|---|
| Overlay | Declares a device with the `compatible` string `p4-display,gpio-demo` and a `demo-gpios` property pointing at GPIO17 |
| Driver | Lists the same `compatible` string. Its probe function claims the pin and drives it high; removing the driver drives it low and releases it |

1. Sync the repository to the Pi.

2. Build the driver:

   ```
   E=~/Rpi3-P4-Display/evidence/03-dt-bound-driver; mkdir -p $E
   cd ~/Rpi3-P4-Display/02-gpio-demo
   make 2>&1 | tee $E/build.txt
   ```

3. Back up the boot configuration once, then compile and install the overlay:

   ```
   sudo cp /boot/firmware/config.txt /boot/firmware/config.txt.orig
   cd ~/Rpi3-P4-Display/02-gpio-demo
   dtc -@ -I dts -O dtb -o p4-gpio-demo.dtbo p4-gpio-demo-overlay.dts
   sudo cp p4-gpio-demo.dtbo /boot/firmware/overlays/
   echo 'dtoverlay=p4-gpio-demo' | sudo tee -a /boot/firmware/config.txt
   sudo reboot
   ```

4. After the reboot, confirm the device exists but has no driver yet:

   ```
   E=~/Rpi3-P4-Display/evidence/03-dt-bound-driver
   ls /sys/bus/platform/devices/ | grep -i demo | tee $E/device.txt
   ls /sys/bus/platform/devices/p4-gpio-demo/ | tee $E/device-before.txt
   sudo gpioinfo gpiochip0 | grep -E "line +17:" | tee $E/gpio-before.txt
   ```

   There is no `driver` entry in the second listing. Measure header pin 11 against ground: about 0 V.

   Check that the module still matches the running kernel, because the reboot may have started a newer one:

   ```
   uname -r
   modinfo -F vermagic ~/Rpi3-P4-Display/02-gpio-demo/p4-gpio-demo.ko
   ```

   If the versions differ, run `make clean` and `make` again. Loading the old module fails with "Invalid module format".

5. Load the driver and look again:

   ```
   sudo insmod ~/Rpi3-P4-Display/02-gpio-demo/p4-gpio-demo.ko
   ls -l /sys/bus/platform/devices/p4-gpio-demo/ | tee $E/device-loaded.txt
   sudo gpioinfo gpiochip0 | grep -E "line +17:" | tee $E/gpio-loaded.txt
   sudo grep -i "GPIO17" /sys/kernel/debug/gpio | tee $E/level-loaded.txt
   ```

   Measure header pin 11: about 3.3 V. The `gpioinfo` line now reads `"p4-gpio-demo"` and `output` where it read `unused` and `input`.

6. Unload it and save the log:

   ```
   sudo rmmod p4-gpio-demo
   ls /sys/bus/platform/devices/p4-gpio-demo/ | tee $E/device-after.txt
   sudo gpioinfo gpiochip0 | grep -E "line +17:" | tee $E/gpio-after.txt
   sudo dmesg | grep -i -E "gpio.demo" | tee $E/dmesg.txt
   ```

7. Remove the overlay line again, so the pin is free for the panel driver later:

   ```
   sudo sed -i '/^dtoverlay=p4-gpio-demo$/d' /boot/firmware/config.txt
   ```

**Done when:** the log shows your probe and remove messages, `gpioinfo` shows the pin owned by your driver only while it is loaded, and the meter agrees.

**Evidence:** `build.txt`, `device.txt`, `device-before.txt`, `gpio-before.txt`, `device-loaded.txt`, `gpio-loaded.txt`, `level-loaded.txt`, `device-after.txt`, `gpio-after.txt`, `dmesg.txt`, and the two voltage readings in the folder's `README.md`.

---

## Step 4: Wiring and power

**Goal:** the display is connected safely and its backlight and supply rails come up.

Power the Pi off before connecting or disconnecting anything.

### 4.1 Ribbon cable

Use the LCD ribbon cable from the P4 kit (the "reverse direction" one, with contacts on opposite faces at the two ends). It goes from J3 on the adapter board to the Pi connector marked DISPLAY.

The Pi's CAMERA connector looks identical, so check the label. The other cable type mirrors the pin order, which connects the Pi's 3.3 V to the adapter's ground.

**With a multimeter,** check before the first power-up, with the Pi unpowered and only the ribbon connected:

| Measure between | Expected |
|---|---|
| Adapter ground (J6 pin 2) and Pi ground (header pin 6) | Continuity |
| Adapter ground (J6 pin 2) and Pi 3.3 V (header pin 1) | No continuity |

**Without a multimeter,** use a ribbon already known to work between this adapter and the P4 board. Connect only the ribbon, power on, and scan for the touch chip:

```
sudo dtparam i2c_vc=on
sudo i2cdetect -y 10
```

An answer at `5d` or `14` proves that 3.3 V, ground and both I2C lines are on the right pins. This is second best: a reversed ribbon is only discovered after power is applied. If nothing answers, power off and unplug at once.

### 4.2 Jumper wires

The J6 header on the adapter carries the signals that are not on the ribbon. The Pi GPIO choices below are a proposal; they avoid the pins that this board's `config.txt` already uses for I2C, SPI and the serial port.

| Adapter J6 pin | Signal | Pi header pin | Needed |
|---|---|---|---|
| 1 | 5 V in | 2 (5 V) | Yes, unless the adapter's USB-C port is powered instead |
| 2 | GND | 6 (GND) | Yes |
| 6 | RESET_LCD | 11 (GPIO17) | Yes. The adapter pulls this low, so the panel stays in reset until the Pi drives it high |
| 5 | LED_CTRL (PWM) | 12 (GPIO18) | No. Leave unconnected until step 9; the backlight is on by default |
| 7 | INT_TP | 13 (GPIO27) | Optional. The touch driver polls if it is absent |
| 8 | RESET_TP | 15 (GPIO22) | Optional. The adapter pulls it high |
| 3, 4 | UPDN, SHLR | none | No. Scan-direction straps, already set on the adapter |

Go by the pin numbers in the adapter schematic and confirm them against the labels printed on the board.

### 4.3 Power-up check

1. Power the Pi on.

2. The backlight should light as soon as 5 V reaches the adapter. No picture is expected yet. Take a photo.

3. With a multimeter, measure the adapter's test points against ground and write the readings down. Without one, a picture from the P4 board shows that the rails work:

   | Test point | Rail | Expected |
   |---|---|---|
   | TP5 | LCD_VDD | 1.8 V |
   | TP4 | LCD_AVDD | 9.6 V |
   | TP2 | LCD_VGH | 18 V |
   | TP1 | LCD_VGL | −6 V |
   | TP3 | LCD_VCOM | about 3.15 V |

4. With a multimeter, check that the Pi can drive the reset line. This holds the pin high until Enter is pressed:

   ```
   sudo gpioset --mode=wait gpiochip0 17=1
   ```

   Measure RESET_LCD on J6 pin 6: about 3.3 V while the command runs. Without a meter, this wire is first proven by the picture in step 8.

**Done when:** the ribbon is proven correct and the backlight is on. With a multimeter, also: the five rails are in range and the reset line follows the command.

**Evidence** (in `evidence/04-wiring-power/` on the Mac): a photo of the wiring, a photo of the lit backlight, and a `README.md` with the ribbon check used and any voltages measured.

---

## Step 5: Talk to the touch chip by hand

**Goal:** confirm which touch chip is fitted and at which address, by reading it directly, before writing any overlay for it.

The touch chip is powered from the ribbon's 3.3 V and its I2C lines are on ribbon pins 11 and 12. On the Pi these are the display I2C bus, which is switched off by default.

1. Enable the display I2C bus:

   ```
   echo 'dtparam=i2c_vc=on' | sudo tee -a /boot/firmware/config.txt
   sudo reboot
   ```

   The board's overlay README also lists `i2c_csi_dsi`, but Ubuntu's device tree does not define it. `sudo dtparam i2c_vc=on` does the same without a reboot, until the next one.

2. After the reboot, list the buses and scan the new one. On this board the display bus is number 10:

   ```
   E=~/Rpi3-P4-Display/evidence/05-touch-chip-by-hand; mkdir -p $E
   i2cdetect -l | tee $E/buses.txt
   sudo i2cdetect -y 10 | tee $E/scan.txt
   ```

   A GT911 answers at `5d` or `14`.

3. Read the chip's product ID. A GT911 keeps it in four bytes at register `0x8140`. Use the address from the scan:

   ```
   sudo i2ctransfer -y 10 w2@0x5d 0x81 0x40 r4 | tee $E/product-id.txt
   ```

   Expected for a GT911: `0x39 0x31 0x31 0x00`, which is the text "911".

**Done when:** a device appears in the scan and its product ID reads back.

**Evidence:** `buses.txt`, `scan.txt`, `product-id.txt`. Record the chip and address in the learning log; step 6 depends on them.

If nothing appears, check the ribbon seating and the 3.3 V on the adapter, then try with RESET_TP (J6 pin 8) unconnected.

---

## Step 6: Touch input

**Goal:** touches arrive in Linux as input events.

The kernel already ships a Goodix driver (`goodix_ts`). The stock `goodix` overlay targets a different I2C bus and address, so this project adds its own overlay.

The overlay is [03-touch/p4-display-touch-overlay.dts](../03-touch/p4-display-touch-overlay.dts). It needs the `dtparam=i2c_vc=on` line added in step 5.

1. Sync the repository to the Pi.

2. Compile and install the overlay:

   ```
   cd ~/Rpi3-P4-Display/03-touch
   dtc -@ -I dts -O dtb -o p4-display-touch.dtbo p4-display-touch-overlay.dts
   sudo cp p4-display-touch.dtbo /boot/firmware/overlays/
   echo 'dtoverlay=p4-display-touch' | sudo tee -a /boot/firmware/config.txt
   sudo reboot
   ```

3. Check that the driver bound to the chip:

   ```
   E=~/Rpi3-P4-Display/evidence/06-touch-input; mkdir -p $E
   lsmod | grep goodix | tee $E/lsmod.txt
   sudo dmesg | grep -i goodix | tee $E/dmesg.txt
   ```

4. Watch the events. Tap each corner of the screen once, then press Ctrl-C. The device was `event0` on this board; run `sudo evtest` without a path to see the list:

   ```
   sudo evtest /dev/input/event0 | tee $E/evtest.txt
   ```

5. Find the orientation. Tap top left, then top right, then press Ctrl-C. This prints only the coordinates:

   ```
   sudo evtest /dev/input/event0 | grep --line-buffered -E "POSITION_[XY]\)" | tee $E/corners.txt
   ```

**Done when:** `evtest` prints `ABS_MT_POSITION_X` and `ABS_MT_POSITION_Y` values that change as a finger moves, with X in 0 to 1023 and Y in 0 to 599.

**Evidence:** `lsmod.txt`, `dmesg.txt`, `evtest.txt`, `corners.txt`, and the coordinates seen at the four corners in the folder's `README.md`.

If the axes are swapped or mirrored, that is fixed with properties in the overlay (`touchscreen-swapped-x-y`, `touchscreen-inverted-x`, `touchscreen-inverted-y`), not in code. Whether they need fixing is only certain once there is a picture, in step 10.

---

## Step 7: Panel driver skeleton

**Goal:** Linux lists a DSI output with the right video mode. The screen stays black; that is expected.

The skeleton is a DSI driver that registers a panel and reports one video mode. It does not yet reset the panel or send it any commands.

The code is in [04-panel/](../04-panel/): `panel-ek79007.c`, a `Makefile` and `p4-display-panel-overlay.dts`.

**Once the overlay is installed, HDMI depends on this driver too.** The Pi's display system waits until every enabled output is ready before it starts any of them. If the panel driver is missing or does not load, HDMI also stays without a display driver. SSH is not affected.

| Setting | Value | Source |
|---|---|---|
| Data lanes | 2 | Adapter schematic; Pi connector |
| Pixel format | RGB888 | Panel datasheet |
| Pixel clock | 50 MHz, so the link runs at 600 Mbps per lane | Learning log, entry 3 |
| Total size with blanking | 1312 × 635, which gives 60 Hz | Datasheet page 37, within the 2-lane limits |
| Kernel API | The 6.8 style (`drm_panel_init`, `mipi_dsi_dcs_write_seq`) | Learning log, entry 4 |

1. Sync the repository to the Pi.

2. Build:

   ```
   E=~/Rpi3-P4-Display/evidence/07-panel-skeleton; mkdir -p $E
   cd ~/Rpi3-P4-Display/04-panel
   make 2>&1 | tee $E/build.txt
   ```

3. Install the module so the kernel can load it automatically at boot:

   ```
   sudo make install
   ```

   Warnings about a missing signing key are expected here.

4. Compile and install the overlay:

   ```
   cd ~/Rpi3-P4-Display/04-panel
   dtc -@ -I dts -O dtb -o p4-display-panel.dtbo p4-display-panel-overlay.dts
   sudo cp p4-display-panel.dtbo /boot/firmware/overlays/
   echo 'dtoverlay=p4-display-panel' | sudo tee -a /boot/firmware/config.txt
   sudo reboot
   ```

5. Check that the driver loaded and that the display stack sees the output:

   ```
   E=~/Rpi3-P4-Display/evidence/07-panel-skeleton
   lsmod | grep ek79007 | tee $E/lsmod.txt
   sudo dmesg | grep -i -E "dsi|panel|ek79007" | tee $E/dmesg.txt
   ls /sys/class/drm/ | tee $E/drm.txt
   cat /sys/class/drm/card*-DSI-1/status /sys/class/drm/card*-DSI-1/modes | tee $E/mode.txt
   sudo modetest -M vc4 -c | tee $E/modetest-connectors.txt
   ```

**Done when:** `drm.txt` has an entry ending in `DSI-1`, and `mode.txt` shows `connected` and `1024x600`.

**Evidence:** `build.txt`, `lsmod.txt`, `dmesg.txt`, `drm.txt`, `mode.txt`, `modetest-connectors.txt`.

If there is no `DSI-1` entry, the overlay did not load or the module was not found at boot. To back out, remove the `dtoverlay=p4-display-panel` line from `/boot/firmware/config.txt` and reboot. If the Pi does not boot, edit that file with the USB drive plugged into the Mac.

---

## Step 8: First picture

**Goal:** a picture on the display.

This step adds the parts of the driver that touch the hardware.

| Addition | Value | Source |
|---|---|---|
| Reset sequence | Reset low, then high, with the delays in the datasheet power-on sequence | Datasheet section 10.1 |
| Select 2-lane mode | Write `0x10` to register `B2h` | Datasheet, register RB2h |
| Other start-up commands | Gamma registers `80h` to `86h`, sleep-out, 120 ms wait | Espressif's ESP-IDF driver |
| Reset pin | `reset-gpios` in the overlay, GPIO17, active low | Adapter schematic; step 4 wiring |
| Video timing | Unchanged from step 7 | Datasheet page 37 |
| Filled gaps and a controlled start of the video | Bits 7, 8 and 9 of the Pi's `DISP0_CTRL` register, set from `ek79007_enable()` | Found by testing; [learning log](learning-log.md) entries 22, 25 and 26 |

Wire J6 pins 1 (5V), 2 (GND) and 6 (RESET_LCD, to GPIO17, header pin 11), as in step 4. Work over SSH, so that a black screen does not stop you.

1. Sync the repository to the Pi, then rebuild and reinstall both the driver and the overlay. The `dtoverlay` line is already in `config.txt`; do not add it again:

   ```
   cd ~/Rpi3-P4-Display/04-panel
   make
   sudo make install
   dtc -@ -I dts -O dtb -o p4-display-panel.dtbo p4-display-panel-overlay.dts
   sudo cp p4-display-panel.dtbo /boot/firmware/overlays/
   sudo reboot
   ```

2. A text login prompt should appear on the display. Take a photo if you like.

3. Save the log and the link speed the Pi chose. The log must contain `video on, gaps filled` and no `failed` or `does not answer`:

   ```
   E=~/Rpi3-P4-Display/evidence/08-first-picture; mkdir -p $E
   sudo dmesg | grep -i -E "dsi|panel|ek79007" | tee $E/dmesg.txt
   sudo grep -E "plld |dsi1" /sys/kernel/debug/clk/clk_summary | tee $E/clocks.txt
   ```

4. Show a test pattern. Use the DSI connector's id from the first command (it was 46 on our Pi):

   ```
   sudo modetest -M vc4 -c | tee $E/modetest-connectors.txt
   sudo modetest -M vc4 -s <connector-id>:1024x600
   ```

   Press Enter to end the test.

5. Reboot once more and check that the picture comes back by itself. The start of the video is the part that can go wrong.

**Done when:** the colour bars are stable, with no rolling, tearing or flicker, and a picture is there again after a reboot.

**Evidence:** `dmesg.txt`, `clocks.txt`, `modetest-connectors.txt`, a note or photo of what was seen, and the final timing values in the folder's `README.md`.

Common failure causes, in the order worth checking:

| Symptom | Likely cause |
|---|---|
| Screen black, `start-up commands failed` in the log | Panel still in reset or without power: check J6 pins 1, 2 and 6 |
| Screen black, no error in the log | The panel rejected the start of the video. Switch the display off and on: `echo 1 \| sudo tee /sys/class/graphics/fb0/blank`, then the same with `0` |
| Picture rolls, tears or flickers | Video timing outside the panel's limits |
| Wrong colours | Pixel format mismatch |

---

## Step 9: Backlight control

**Goal:** brightness is adjustable from Linux, and the backlight turns off when the screen blanks.

Until this step the backlight runs at full brightness, because nothing is connected to its control pin. The dimming uses PWM (pulse-width modulation): the Pi switches the pin on and off 5000 times a second, and the share of time it is on sets the brightness.

1. Power off and connect J6 pin 5 to the Pi's GPIO18 (header pin 12). The board's label for J6 pin 5 is `PWM`; the schematic calls the same signal LED_CTRL.

   The backlight now stays off after a normal boot. That is expected: the Pi does not drive the pin yet. To check the wire, drive the pin high by hand; the backlight must come on until you press Ctrl-C:

   ```
   sudo gpioset -m signal gpiochip0 18=1
   ```

2. This board's `config.txt` has `dtparam=audio=on`. It drives the headphone jack, which takes its timing from the same PWM clock as the backlight. Turn it off, so that sound cannot disturb the brightness. HDMI sound is not affected. The first command keeps a copy of the file:

   ```
   sudo cp /boot/firmware/config.txt /boot/firmware/config.txt.before-step9
   sudo sed -i 's/^dtparam=audio=on/dtparam=audio=off/' /boot/firmware/config.txt
   ```

3. The overlay now switches on the PWM hardware, describes the backlight and links it to the panel. The driver looks the backlight up in `probe`. Sync, then rebuild and reinstall both, and reboot:

   ```
   cd ~/Rpi3-P4-Display/04-panel
   make
   sudo make install
   dtc -@ -I dts -O dtb -o p4-display-panel.dtbo p4-display-panel-overlay.dts
   sudo cp p4-display-panel.dtbo /boot/firmware/overlays/
   sudo reboot
   ```

4. Change the brightness, from 0 (off) to 255 (full), and watch the screen:

   ```
   E=~/Rpi3-P4-Display/evidence/09-backlight; mkdir -p $E
   ls /sys/class/backlight/ | tee $E/backlight.txt
   cat /sys/class/backlight/*/max_brightness | tee -a $E/backlight.txt
   echo 20 | sudo tee /sys/class/backlight/*/brightness
   echo 200 | sudo tee /sys/class/backlight/*/brightness
   ```

5. Blank and unblank the screen, and confirm the backlight follows:

   ```
   echo 1 | sudo tee /sys/class/graphics/fb0/blank
   echo 0 | sudo tee /sys/class/graphics/fb0/blank
   ```

**Done when:** the screen visibly dims and brightens as the value changes, and the backlight goes dark while blanked.

**Evidence:** `backlight.txt`, and what was seen at the two brightness levels and while blanked, in the folder's `README.md`.

---

## Step 10: Touch and picture together

**Goal:** a line appears on the screen under your finger.

Files added to the repository in this step: `05-touch-paint/touch-paint.c`, `05-touch-paint/Makefile`. The program reads touch events from the input device and draws to the screen's framebuffer. It needs no desktop.

1. Sync the repository to the Pi and build:

   ```
   E=~/Rpi3-P4-Display/evidence/10-touch-and-picture; mkdir -p $E
   cd ~/Rpi3-P4-Display/05-touch-paint
   make 2>&1 | tee $E/build.txt
   ```

2. Run it, touch the red box at the top left, then write something and touch all four corners. Press Ctrl-C to stop:

   ```
   sudo ./touch-paint | tee $E/corners.txt
   ```

   To save the drawing, copy the screen's memory from a second SSH session before you press Ctrl-C. The file holds raw pixels: 1024 x 600, 16 bits each (RGB565).

   ```
   sudo head -c 1228800 /dev/fb0 > /tmp/screen.raw
   ```

3. The touch overlay already has the two lines our display needed, `touchscreen-inverted-x` and `touchscreen-inverted-y`. If you installed it before they were added, reinstall it and reboot:

   ```
   cd ~/Rpi3-P4-Display/03-touch
   dtc -@ -I dts -O dtb -o p4-display-touch.dtbo p4-display-touch-overlay.dts
   sudo cp p4-display-touch.dtbo /boot/firmware/overlays/
   sudo reboot
   ```

**Done when:** the drawn line stays under the finger across the whole screen, including the corners.

**Evidence:** `build.txt`, `corners.txt`, a picture of the drawing, and the axis properties that were needed in the folder's `README.md`.

---

## Step 11: Survives reboots and updates

**Goal:** the display and touch work after a cold boot with no manual steps, and the driver is rebuilt automatically when the kernel is updated.

Files added to the repository in this step: `04-panel/dkms.conf`. DKMS is the standard tool that rebuilds out-of-tree modules for each new kernel.

1. Confirm the final `config.txt` lines:

   ```
   E=~/Rpi3-P4-Display/evidence/11-reboots-updates; mkdir -p $E
   grep -n -E "p4-display|i2c_vc|audio" /boot/firmware/config.txt | tee $E/config.txt
   ```

2. If the kernel was held in step 1, release it with `sudo apt-mark unhold linux-image-raspi linux-headers-raspi`. Then remove the copy that `make install` put in place, and register the driver with DKMS. The name and version come from `dkms.conf`. The install takes about a minute:

   ```
   sudo apt install -y dkms
   cd ~/Rpi3-P4-Display/04-panel
   make clean
   sudo rm -f /lib/modules/$(uname -r)/updates/panel-ek79007.ko
   sudo dkms add ~/Rpi3-P4-Display/04-panel
   sudo dkms install panel-ek79007/1.0
   dkms status
   modinfo -n panel_ek79007
   ```

   The last command must print a path that contains `updates/dkms`.

   If another kernel is installed (`ls /lib/modules`), test the automatic rebuild with the script that Ubuntu runs when it installs a kernel:

   ```
   { sudo /etc/kernel/postinst.d/dkms <other-kernel-version>; dkms status; } | tee $E/dkms.txt
   ```

   **From now on, do not use `sudo make install`.** DKMS keeps its own copy of the source in `/usr/src`, and two installed copies of the driver would get in each other's way. After changing the driver, give DKMS the new source and reboot:

   ```
   cd ~/Rpi3-P4-Display/04-panel
   make clean
   sudo dkms remove panel-ek79007/1.0 --all
   sudo rm -r /usr/src/panel-ek79007-1.0
   sudo dkms add ~/Rpi3-P4-Display/04-panel
   sudo dkms install panel-ek79007/1.0
   ```

3. Shut down with `sudo poweroff`, unplug the power (and the display's USB-C cable, if it has one), wait ten seconds, and plug it in. After it boots, the login screen must appear by itself. Then check all three functions:

   ```
   E=~/Rpi3-P4-Display/evidence/11-reboots-updates
   {
     cat /sys/class/drm/card*-DSI-1/status
     lsmod | grep -E "ek79007|goodix"
     cat /sys/class/backlight/*/brightness
     sudo dmesg | grep -i -E "ek79007|goodix"
   } 2>&1 | tee $E/cold-boot-1.txt
   ```

4. Repeat item 3, saving to `cold-boot-2.txt`.

5. After the first real kernel update, confirm the module was rebuilt and the two `.dtbo` files are still in `/boot/firmware/overlays/`. Record the result in the learning log.

**Done when:** two cold boots in a row bring up picture, touch and backlight control, and `dkms status` lists the module as installed.

**Evidence:** `config.txt`, `dkms.txt`, `cold-boot-1.txt`, `cold-boot-2.txt`.

---

## Step 12: Port to the Pi 3B+ (optional)

**Dropped on 2026-12-29.** The Pi 4 is the only target. The notes below are kept in case someone wants them; none of it has been tested.

**Goal:** the same driver on the board the project first targeted.

The 3B+ has the same connector and pinout. Its DSI clock source is believed to run at 2 GHz, not 3 GHz, so its available link speeds differ. Read it from the board first:

```
E=~/Rpi3-P4-Display/evidence/12-pi3bplus; mkdir -p $E
sudo grep -E "plld " /sys/kernel/debug/clk/clk_summary | tee $E/clocks.txt
```

If it reads 2 GHz, use a video timing whose pixel clock is at most 41.6 MHz, so the link lands on 500 Mbps per lane. The panel's minimum blanking (1114 × 610 total at 60 Hz) fits.

**Done when:** the 3B+ shows the same boot text and colour bars as in step 8.

**Evidence:** `clocks.txt`, the timing used, and a photo.

---

## Step 13: Upstream the 2-lane support (optional)

**Goal:** a real kernel contribution.

The mainline driver `panel-lxd-m9189a.c` supports this chip in 4-lane mode only. The work is to port the 2-lane support to the current kernel API, add the device tree binding, run `scripts/checkpatch.pl`, and send the patches to the `dri-devel` mailing list.

**Done when:** the patch series is posted.

**Evidence:** a link to the mailing-list thread in the learning log.

---

## Step 14: Screen off and on without shaking, wake by tap

**Goal:** on Ubuntu Desktop, the picture is steady when the screen comes back after being off, and a tap brings it back without a keyboard or mouse.

Files added or changed in this step: `04-panel/panel-ek79007.c` (datasheet order for switching on and off, self-driving mode), and the new folder `06-touch-wake/`.

1. Set up Ubuntu Desktop. The overlays and the driver are the same as on Ubuntu Server. After syncing the repository to the Pi:

   ```
   sudo apt install -y dkms build-essential linux-headers-$(uname -r) linux-headers-raspi
   cd ~/Rpi3-P4-Display/03-touch && dtc -@ -I dts -O dtb -o p4-display-touch.dtbo p4-display-touch-overlay.dts
   cd ~/Rpi3-P4-Display/04-panel && dtc -@ -I dts -O dtb -o p4-display-panel.dtbo p4-display-panel-overlay.dts
   sudo cp ~/Rpi3-P4-Display/03-touch/*.dtbo ~/Rpi3-P4-Display/04-panel/*.dtbo /boot/firmware/overlays/
   ```

   `linux-headers-raspi` must be there before the first system update. Without it, an update brings a new kernel but not the files DKMS needs to rebuild the driver. If the system is behind on updates, this package also installs the newest kernel.

   Put the same lines into `/boot/firmware/config.txt` as in steps 6, 7 and 9 (they are listed in `evidence/11-reboots-updates/config.txt`). Then register the driver and reboot:

   ```
   sudo dkms add ~/Rpi3-P4-Display/04-panel
   sudo dkms install panel-ek79007/1.0
   sudo reboot
   ```

   If the driver was installed before this step, refresh it with the commands in step 11, item 2.

2. If a mouse is connected, the desktop does not offer its on-screen keyboard. Switch it on, in a terminal on the desktop itself:

   ```
   gsettings set org.gnome.desktop.a11y.applications screen-keyboard-enabled true
   ```

3. Check that the self-driving mode is on. It must print `Y`:

   ```
   cat /sys/module/panel_ek79007/parameters/drive_when_off
   ```

4. Compare the two modes. Let the desktop show its login screen, switch the screen off for 20 seconds, and watch the bottom right corner when it comes back. `N` shakes in most runs, `Y` must not:

   ```
   P=/sys/module/panel_ek79007/parameters/drive_when_off
   F=/sys/class/graphics/fb0/blank
   sudo chvt 3
   echo N | sudo tee $P; echo 1 | sudo tee $F; sleep 20; echo 0 | sudo tee $F
   ```

   Wait two minutes for the shaking to fade, then run the last line again with `Y`. Finish with `echo Y | sudo tee $P` and `sudo chvt 1`. One run of each proves little: repeat them, and let someone judge who does not know which mode is on.

5. Install the tap-to-wake program. It starts now and at every boot:

   ```
   cd ~/Rpi3-P4-Display/06-touch-wake
   make
   sudo make install
   systemctl status touch-wake
   ```

6. Unplug the keyboard and mouse. Leave the Pi alone until the screen goes black (5 minutes by default), then tap it once. Save the log:

   ```
   E=~/Rpi3-P4-Display/evidence/14-screen-off-and-wake; mkdir -p $E
   sudo journalctl -b -o short-iso | grep -E "panel-ek79007|touch-wake" | tail -6 | tee $E/tap-to-wake.txt
   ```

**Done when:** the picture is steady after every off/on, and the log shows `panel off, driving itself`, the tap, and `panel on` in that order.

**Evidence:** `rounds.txt`, `other-runs.txt`, `cycles.txt`, `tap-to-wake.txt`.

**Do not** write to the DSI registers by hand (`/dev/mem`) to switch the panel. One such test was followed at once by a complete freeze of the Pi; see entry 33 of the learning log.
