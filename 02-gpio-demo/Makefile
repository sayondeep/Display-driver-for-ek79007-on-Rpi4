# Builds p4-gpio-demo.ko against the headers of the running kernel.
# Run "make" on the Pi; see step 3 of docs/development-steps.md.

obj-m += p4-gpio-demo.o

KDIR ?= /lib/modules/$(shell uname -r)/build

all:
	$(MAKE) -C $(KDIR) M=$(CURDIR) modules

clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) clean

.PHONY: all clean
