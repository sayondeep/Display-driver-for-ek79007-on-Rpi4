/*
 * Step 10 of docs/development-steps.md: draws a line under each finger.
 *
 * An ordinary program, not a driver. It reads touches from the kernel's input
 * system and writes pixels straight to the screen's memory, so it needs no
 * desktop.
 *
 *   sudo ./touch-paint     draw; press Ctrl-C to stop
 *
 * It first draws a frame around the edge of the screen, with a red box at the
 * top left of the picture.
 */
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

#include <linux/fb.h>
#include <linux/input.h>
#include <linux/kd.h>

#define FINGERS	10	/* more than the touch chip can report */
#define BRUSH	3	/* the line is 2 * BRUSH + 1 pixels wide */

static uint8_t *screen;
static struct fb_var_screeninfo var;	/* width, height, colour layout */
static struct fb_fix_screeninfo fix;	/* bytes per line */

/* One entry for each finger that can be down at the same time. */
static struct finger {
	int down;
	int x, y;		/* where it is now, in touch units */
	int drawn;		/* 1 once the line has a starting point */
	int last_x, last_y;	/* where the line ends so far, in pixels */
} fingers[FINGERS];

static const uint32_t colours[] = {
	0xffff00, 0x00ffff, 0xff00ff, 0x00ff00, 0xffffff,
};

static volatile sig_atomic_t stop;

static void on_signal(int sig)
{
	(void)sig;
	stop = 1;
}

/* Turn 0xRRGGBB into the bits this screen uses, and store it. */
static void pixel(int x, int y, uint32_t rgb)
{
	uint8_t *p;
	uint32_t v;

	if (x < 0 || y < 0 || x >= (int)var.xres || y >= (int)var.yres)
		return;

	v = ((rgb >> 16 & 0xff) >> (8 - var.red.length)) << var.red.offset |
	    ((rgb >> 8 & 0xff) >> (8 - var.green.length)) << var.green.offset |
	    ((rgb & 0xff) >> (8 - var.blue.length)) << var.blue.offset;

	p = screen + y * fix.line_length + x * var.bits_per_pixel / 8;
	if (var.bits_per_pixel == 16)
		*(uint16_t *)p = v;
	else
		*(uint32_t *)p = v;
}

static void box(int x0, int y0, int x1, int y1, uint32_t rgb)
{
	for (int y = y0; y <= y1; y++)
		for (int x = x0; x <= x1; x++)
			pixel(x, y, rgb);
}

/* Touches arrive about 60 times a second, so join them up with lines. */
static void line(int x0, int y0, int x1, int y1, uint32_t rgb)
{
	int dx = x1 - x0, dy = y1 - y0;
	int steps = abs(dx) > abs(dy) ? abs(dx) : abs(dy);

	for (int i = 0; i <= steps; i++) {
		int x = x0 + (steps ? dx * i / steps : 0);
		int y = y0 + (steps ? dy * i / steps : 0);

		box(x - BRUSH, y - BRUSH, x + BRUSH, y + BRUSH, rgb);
	}
}

/* Find the touch screen by its name; event numbers can change at each boot. */
static int open_touch(void)
{
	DIR *dir = opendir("/dev/input");
	struct dirent *e;
	int found = -1;

	while (dir && found < 0 && (e = readdir(dir))) {
		char path[300], name[128] = "";
		int fd;

		if (strncmp(e->d_name, "event", 5))
			continue;
		snprintf(path, sizeof(path), "/dev/input/%s", e->d_name);
		fd = open(path, O_RDONLY);
		if (fd < 0)
			continue;
		ioctl(fd, EVIOCGNAME(sizeof(name) - 1), name);
		if (strstr(name, "Goodix")) {
			printf("touch:  %s (%s)\n", path, name);
			found = fd;
		} else {
			close(fd);
		}
	}
	if (dir)
		closedir(dir);
	return found;
}

/* The kernel has sent a complete set of changes: draw them. */
static void draw(int max_x, int max_y)
{
	for (int i = 0; i < FINGERS; i++) {
		struct finger *f = &fingers[i];
		int x, y;

		if (!f->down) {
			f->drawn = 0;
			continue;
		}

		x = f->x * ((int)var.xres - 1) / max_x;
		y = f->y * ((int)var.yres - 1) / max_y;
		if (!f->drawn) {
			printf("finger %d down at %d, %d\n", i, x, y);
			f->last_x = x;
			f->last_y = y;
			f->drawn = 1;
		}
		line(f->last_x, f->last_y, x, y,
		     colours[i % (sizeof(colours) / sizeof(colours[0]))]);
		f->last_x = x;
		f->last_y = y;
	}
}

int main(void)
{
	struct sigaction sa = { .sa_handler = on_signal };
	struct input_absinfo ax, ay;
	struct input_event ev;
	int fb, tty, touch, slot = 0;

	setvbuf(stdout, NULL, _IOLBF, 0);

	fb = open("/dev/fb0", O_RDWR);
	if (fb < 0 || ioctl(fb, FBIOGET_VSCREENINFO, &var) ||
	    ioctl(fb, FBIOGET_FSCREENINFO, &fix)) {
		perror("/dev/fb0");
		return 1;
	}
	if (var.bits_per_pixel != 16 && var.bits_per_pixel != 32) {
		fprintf(stderr, "cannot draw with %u bits per pixel\n",
			var.bits_per_pixel);
		return 1;
	}
	screen = mmap(NULL, (size_t)fix.line_length * var.yres,
		      PROT_READ | PROT_WRITE, MAP_SHARED, fb, 0);
	if (screen == MAP_FAILED) {
		perror("mmap");
		return 1;
	}

	touch = open_touch();
	if (touch < 0 || ioctl(touch, EVIOCGABS(ABS_MT_POSITION_X), &ax) ||
	    ioctl(touch, EVIOCGABS(ABS_MT_POSITION_Y), &ay) ||
	    ax.maximum <= 0 || ay.maximum <= 0) {
		fprintf(stderr, "no usable touch screen found (run with sudo?)\n");
		return 1;
	}
	printf("screen: %u x %u, touch: %d x %d\n", var.xres, var.yres,
	       ax.maximum + 1, ay.maximum + 1);

	/* No SA_RESTART, so that Ctrl-C interrupts the read() below. */
	sigaction(SIGINT, &sa, NULL);
	sigaction(SIGTERM, &sa, NULL);

	/* Ask the text console to stop drawing over us. */
	tty = open("/dev/tty0", O_RDWR);
	if (tty < 0 || ioctl(tty, KDSETMODE, KD_GRAPHICS))
		perror("text console may draw over the picture");

	box(0, 0, var.xres - 1, var.yres - 1, 0x000000);
	box(0, 0, var.xres - 1, 1, 0x808080);
	box(0, var.yres - 2, var.xres - 1, var.yres - 1, 0x808080);
	box(0, 0, 1, var.yres - 1, 0x808080);
	box(var.xres - 2, 0, var.xres - 1, var.yres - 1, 0x808080);
	box(0, 0, 59, 59, 0xff0000);

	while (!stop) {
		ssize_t n = read(touch, &ev, sizeof(ev));

		if (n != sizeof(ev)) {
			if (n < 0 && errno == EINTR)
				continue;
			perror("reading touches");
			break;
		}

		if (ev.type == EV_ABS) {
			/*
			 * The slot says which finger the next values are for.
			 * Only values that changed are sent.
			 */
			if (ev.code == ABS_MT_SLOT)
				slot = ev.value;
			if (slot < 0 || slot >= FINGERS)
				continue;
			if (ev.code == ABS_MT_TRACKING_ID)
				fingers[slot].down = ev.value >= 0;
			else if (ev.code == ABS_MT_POSITION_X)
				fingers[slot].x = ev.value;
			else if (ev.code == ABS_MT_POSITION_Y)
				fingers[slot].y = ev.value;
		} else if (ev.type == EV_SYN && ev.code == SYN_REPORT) {
			draw(ax.maximum, ay.maximum);
		}
	}

	if (tty >= 0)
		ioctl(tty, KDSETMODE, KD_TEXT);
	printf("stopped\n");
	return 0;
}
