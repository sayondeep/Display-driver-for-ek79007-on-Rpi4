# Learning and implementation plan

The project is split into small steps. Each step teaches one idea, builds one thing, ends with something you can show, and leaves evidence in the repository that it worked.

The commands for each step are in [development-steps.md](development-steps.md); the step numbers match. What was learned along the way goes in the [learning log](learning-log.md).

## Rules for every step

A step is finished only when all four are true:

1. **It works.** The "show" in the table below can be demonstrated on the bench.
2. **Evidence is saved.** Command output and photos are in `evidence/NN-name/` in this repository.
3. **The log is updated.** The learning log has an entry for what the step taught, including anything that went wrong.
4. **It is committed.** One commit per finished step, so the history reads as the project's progress.

Evidence is the raw output of the commands, saved to text files, plus a photo or short video where the result is something you see. Each evidence folder has a short `README.md` saying what was run, on which date, and what the result was.

If a step fails, the failure is evidence too: save the output, write the log entry, and fix the step's commands before moving on.

## Stages at a glance

| Stage | Steps | Hardware needed | Outcome |
|---|---|---|---|
| A. Foundations | 1 to 3 | Pi only | You can build, load and bind your own kernel driver |
| B. Hardware bring-up | 4 to 5 | Pi and display | The display is powered safely and the touch chip answers |
| C. Touch | 6 | Pi and display | Touch events reach Linux |
| D. Display | 7 to 9 | Pi and display | Picture and dimmable backlight from your own driver |
| E. Finished product | 10 to 11 | Pi and display | Touch and picture work together and survive reboots |
| F. Optional | 12 to 13 | Pi 3B+; none | Second board; a patch for mainline Linux |
| G. Daily use | 14 | Pi and display | Steady picture after the screen was off; a tap wakes it |

Stage A carries no hardware risk: nothing is connected to the display until step 4.

## The steps

### Stage A: Foundations

| Step | You learn | You build | You show | Evidence saved |
|---|---|---|---|---|
| 1. Build setup | How a module is built against the running kernel's headers | Nothing; install tools | The compiler and the headers are present | Output of the version and header checks |
| 2. First module | Module load and unload, the kernel log, the kernel build system | `01-hello/` | Your message appears in the kernel log on load and on unload | Build output and kernel log lines |
| 3. A driver bound from the device tree | Overlays, how `compatible` matches a driver to a device, probe and remove, managed resources, GPIO control | `02-gpio-demo/`, driver and overlay | Loading your driver drives a header pin high; unloading releases it | Kernel log, the pin's owner as listed by `gpioinfo`, the measured voltage |

Step 3 is the bridge from "a module that prints" to "a driver for a device". The panel driver in stage D has the same shape with more inside it.

### Stage B: Hardware bring-up

| Step | You learn | You build | You show | Evidence saved |
|---|---|---|---|---|
| 4. Wiring and power | Reading a schematic for power and reset; checking before powering | The wiring | The backlight lights and the five supply rails measure correctly | Photo of the lit panel; table of measured voltages |
| 5. Talk to the touch chip by hand | I2C buses, addresses and registers, from user space | Nothing; one `config.txt` line | The chip answers on the bus and reports its product ID | Bus scan and the ID bytes read back |

### Stage C: Touch

| Step | You learn | You build | You show | Evidence saved |
|---|---|---|---|---|
| 6. Touch input | Describing an I2C device in an overlay; the input subsystem; reading an existing driver | `03-touch/`, an overlay | Coordinates printed by `evtest` follow your finger | Captured event stream; coordinates at the four corners |

Optional extra for step 6: write your own minimal touch driver in place of the kernel's. It adds I2C transfers, interrupt handling and input-device registration to what you have learned.

### Stage D: Display

| Step | You learn | You build | You show | Evidence saved |
|---|---|---|---|---|
| 7. Panel driver skeleton | The DSI device model, the panel interface, video modes, how the overlay links panel and DSI host | `04-panel/`, driver (no start-up commands yet) and overlay | Linux lists a DSI output with a 1024 × 600 mode. The screen stays black | Output listing the connector and its mode; kernel log |
| 8. First picture | Power sequencing from a datasheet, DSI commands, link-speed arithmetic | Reset sequence, start-up commands and final timing in `04-panel/` | Boot text and colour bars on the display | Photo of each; the link speed the Pi chose; the timing used |
| 9. Backlight control | The PWM and backlight subsystems; linking a backlight to a panel | Backlight node in the `04-panel/` overlay | Brightness changes from the command line and the backlight turns off when the screen blanks | Photos at two brightness levels; the values written |

Step 7 exists so that step 8 has only one thing left to get right. If step 8 shows a black screen, the connector, mode and overlay are already known to be good.

### Stage E: Finished product

| Step | You learn | You build | You show | Evidence saved |
|---|---|---|---|---|
| 10. Touch and picture together | Reading input events and drawing to the screen from a program; aligning touch and display coordinates | `05-touch-paint/`, a small finger-paint program | A line appears under your finger as you draw | Photo or video; corner coordinates after any axis fix |
| 11. Survives reboots and updates | Installing modules properly; automatic rebuilds on kernel updates | Install setup in `04-panel/` | Two cold boots in a row bring up picture, touch and backlight with no manual steps | Boot log from both boots; module install status |

### Stage F: Optional

| Step | You learn | You build | You show | Evidence saved |
|---|---|---|---|---|
| 12. Port to the Pi 3B+ (dropped 2026-12-29) | How a different clock source changes the timing choice | A second video mode | The same picture on the 3B+ | Clock reading, timing used, photo |
| 13. Upstream the 2-lane support | The kernel contribution process | A patch series against mainline | The patches on the mailing list | Link to the thread |

### Stage G: Daily use

Added on 2026-12-29, after trying the display with Ubuntu Desktop.

| Step | You learn | You build | You show | Evidence saved |
|---|---|---|---|---|
| 14. Screen off and wake by tap | Why an LCD must be driven all the time; blind tests; virtual input devices; a systemd service | A self-driving mode in `04-panel/`; `06-touch-wake/` | No shaking after the screen was off; a tap wakes it | Blind test rounds; kernel log of an off, a tap and an on |

## Choices made in this plan

These are my recommendations. Each can be changed before its step starts.

| Choice | Recommendation | Alternative |
|---|---|---|
| Touch driver | Use the kernel's Goodix driver, with writing your own as an optional extra | Write your own from the start: more learning, slower to a working touchscreen |
| Demo in step 10 | A small finger-paint program in this repository, run from the console | Install a desktop or compositor: closer to a product, more setup on Ubuntu Server |
| Order of touch and display | Touch first, because I2C is easy to inspect when it fails | Display first: more satisfying, harder to debug |
| Surviving kernel updates | DKMS, the standard tool for rebuilding out-of-tree modules | Rebuild by hand after each update |
