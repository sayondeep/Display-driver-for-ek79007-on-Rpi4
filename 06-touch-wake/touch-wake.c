/*
 * Wakes the desktop's screen when the touch screen is tapped.
 *
 * GNOME ignores touches while the screen is off; only a key or a mouse wakes
 * it. This program waits for a touch and, if the backlight is off at that
 * moment, presses the "wake up" key on a virtual keyboard. While the screen is
 * on it does nothing.
 *
 * Runs in the background as root, started by touch-wake.service.
 */
#include <dirent.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <linux/input.h>
#include <linux/uinput.h>

/* 0 = on, anything else = off. */
#define BACKLIGHT "/sys/class/backlight/p4-display-backlight/bl_power"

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
		fd = open(path, O_RDONLY | O_CLOEXEC);
		if (fd < 0)
			continue;
		ioctl(fd, EVIOCGNAME(sizeof(name) - 1), name);
		if (strstr(name, "Goodix"))
			found = fd;
		else
			close(fd);
	}
	if (dir)
		closedir(dir);
	return found;
}

/* Ask the kernel for a virtual keyboard that has only one key. */
static int create_keyboard(void)
{
	struct uinput_setup setup = {
		.id.bustype = BUS_VIRTUAL,
		.name = "touch-wake",
	};
	int fd = open("/dev/uinput", O_WRONLY | O_CLOEXEC);

	if (fd < 0 || ioctl(fd, UI_SET_EVBIT, EV_KEY) ||
	    ioctl(fd, UI_SET_KEYBIT, KEY_WAKEUP) ||
	    ioctl(fd, UI_DEV_SETUP, &setup) || ioctl(fd, UI_DEV_CREATE))
		return -1;
	return fd;
}

static int send(int fd, int type, int code, int value)
{
	struct input_event ev = { .type = type, .code = code, .value = value };

	return write(fd, &ev, sizeof(ev)) == sizeof(ev) ? 0 : -1;
}

static int screen_is_off(void)
{
	char c = '0';
	int fd = open(BACKLIGHT, O_RDONLY | O_CLOEXEC);

	if (fd < 0)
		return 0;
	if (read(fd, &c, 1) != 1)
		c = '0';
	close(fd);
	return c != '0';
}

int main(void)
{
	struct input_event ev;
	int touch = open_touch();
	int keys = create_keyboard();

	setvbuf(stdout, NULL, _IOLBF, 0);

	/* systemd starts the program again after a failure. */
	if (touch < 0 || keys < 0) {
		fprintf(stderr, "no %s\n", touch < 0 ? "touch screen" :
			"virtual keyboard (run as root?)");
		return 1;
	}

	while (read(touch, &ev, sizeof(ev)) == sizeof(ev)) {
		if (ev.type != EV_KEY || ev.code != BTN_TOUCH || !ev.value)
			continue;
		if (!screen_is_off())
			continue;

		if (send(keys, EV_KEY, KEY_WAKEUP, 1) ||
		    send(keys, EV_SYN, SYN_REPORT, 0) ||
		    send(keys, EV_KEY, KEY_WAKEUP, 0) ||
		    send(keys, EV_SYN, SYN_REPORT, 0)) {
			perror("virtual keyboard");
			return 1;
		}
		printf("tap while the screen was off: waking it\n");
	}

	perror("reading touches");
	return 1;
}
