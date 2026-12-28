# Builds panel-ek79007.ko against the headers of the running kernel.
# Run on the Pi; see step 7 of docs/development-steps.md.
#
#   make               build the module
#   sudo make install  put it where the kernel looks at boot

obj-m += panel-ek79007.o

KDIR ?= /lib/modules/$(shell uname -r)/build

all:
	$(MAKE) -C $(KDIR) M=$(CURDIR) modules

install:
	$(MAKE) -C $(KDIR) M=$(CURDIR) modules_install
	depmod -a

clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) clean

.PHONY: all install clean
