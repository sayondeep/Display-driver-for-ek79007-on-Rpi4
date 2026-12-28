# Using the display from another project

What a new project needs to know to show something on this display, for example a camera stream. How the display works inside is in the [learning log](learning-log.md) and is not needed for that.

## What you get

| Item | Value |
|---|---|
| Board and system | Raspberry Pi 4, Ubuntu 24.04 (64-bit), kernel 6.8 raspi |
| Desktop | Ubuntu Server: none, the screen shows a text login. Ubuntu Desktop: also works, on a separate drive |
| Display | `DSI-1` on `/dev/dri/card1`, 1024 × 600, 60 Hz, landscape. The number in `card1` can change; `/dev/dri/by-path/platform-gpu-card` always points to it |
| Simple drawing | `/dev/fb0`, 16 bits per pixel (RGB565), 2048 bytes per line |
| Touch | Input device named "Goodix Capacitive TouchScreen", up to 5 fingers. Positions match the picture: 0 to 1023 across, 0 to 599 down |
| Backlight | `/sys/class/backlight/p4-display-backlight/brightness`, 0 (off) to 255 (full) |
| Sound | The headphone jack is switched off. HDMI sound is not affected |

To make the screen dark for a while, write `4` to `/sys/class/backlight/p4-display-backlight/bl_power`, and `0` to light it again. That is quicker than switching the display off, and a player can keep running. On Ubuntu Desktop, a tap wakes a screen that the desktop has switched off.

It all comes up by itself at boot. A new project does not need to install or change any driver.

## For playing video

- **Hardware decoding is present:** H.264 on `/dev/video10` (`bcm2835-codec-decode`), H.265 on `/dev/video19` (`rpivid`). Neither has been tested with this display.
- **No player is installed yet:** no GStreamer, FFmpeg, mpv or VLC.
- **No desktop is needed.** A player can draw straight to the display through KMS, for example GStreamer's `kmssink` or mpv with `--vo=drm`.
- **Shape:** the screen is 1024 × 600, slightly narrower than 16:9. A 16:9 picture fits as 1024 × 576 with thin black bars. A camera's low-resolution second stream may be enough and is much less work than 1080p or 4K.
- **One owner at a time.** Only one program can control the display. The text console gives way while a player runs.
- **Access rights:** the `ubuntu` user is not in the `video`, `render` or `input` groups. Add it, or use `sudo`.

## Do not

- Change the display mode or its timings. Use 1024 × 600 at 60 Hz as it is.
- Send commands to the panel (DCS) while a picture is showing, or write to the DSI registers through `/dev/mem`. That can freeze the Pi.
- Remove these lines from `/boot/firmware/config.txt`: `dtoverlay=vc4-kms-v3d`, `dtparam=i2c_vc=on`, `dtoverlay=p4-display-touch`, `dtoverlay=p4-display-panel`.
- Use GPIO17 (panel reset) or GPIO18 (backlight) for anything else.
- Turn `dtparam=audio` back on without checking the backlight. The two share a clock.

## If the screen is black

1. Is the backlight on? `cat /sys/class/backlight/p4-display-backlight/{brightness,bl_power}` should give a number above 0, then `0`.
2. Switch the display off and on. This restarts the video link:

   ```
   echo 1 | sudo tee /sys/class/graphics/fb0/blank
   echo 0 | sudo tee /sys/class/graphics/fb0/blank
   ```

3. After a kernel update, `dkms status` must list `panel-ek79007` as installed for the running kernel (`uname -r`).

The panel does not recover by itself if its video signal is interrupted. That has not happened in normal use, including under heavy memory load, but long hours of video have not been tested. For a display that runs all day, plan a way to notice and repeat step 2.
