# Builds hello.ko against the headers of the running kernel.
# Run "make" on the Pi; see step 2 of docs/development-steps.md.

obj-m += hello.o

KDIR ?= /lib/modules/$(shell uname -r)/build

all:
	$(MAKE) -C $(KDIR) M=$(CURDIR) modules

clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) clean

.PHONY: all clean
