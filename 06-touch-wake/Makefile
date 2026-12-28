# Builds touch-wake, only useful on a system with a desktop. Run on the Pi.
#
#   make               build the program
#   sudo make install  install it and start it now and at every boot

CFLAGS ?= -O2 -Wall -Wextra

touch-wake: touch-wake.c

install: touch-wake
	install -m 755 touch-wake /usr/local/bin/
	install -m 644 touch-wake.service /etc/systemd/system/
	systemctl daemon-reload
	systemctl enable touch-wake
	systemctl restart touch-wake

clean:
	rm -f touch-wake

.PHONY: install clean
